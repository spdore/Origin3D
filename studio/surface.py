import bpy
import bmesh
import numpy as np
from mathutils import Vector, Matrix
from collections import defaultdict
import math
import materials
from bridge import Frame
CONVERT=np.asarray([[1,0,0],[0,0,1],[0,-1,0]],np.float32)
def vec(p):
    return Vector((float(p[0]),-float(p[2]),float(p[1])))
def chunks(groups,key,p,f,c):
    a=groups[key]
    count=sum(len(item[0]) for item in a)
    c=np.broadcast_to(np.asarray(c,np.float32),(len(p),3))
    a.append((p,f+count,c))
def newmesh(label,mat,p,f,c=None,smooth=True,weld=False):
    mesh=bpy.data.meshes.new(label)
    mesh.vertices.add(len(p))
    mesh.vertices.foreach_set('co',np.ascontiguousarray(p@CONVERT,dtype=np.float32).ravel())
    mesh.loops.add(f.size)
    mesh.loops.foreach_set('vertex_index',np.ascontiguousarray(f,dtype=np.int32).ravel())
    mesh.polygons.add(len(f))
    mesh.polygons.foreach_set('loop_start',np.arange(0,f.size,f.shape[1],dtype=np.int32))
    if c is not None:
        color=mesh.attributes.new('Finish','FLOAT_COLOR','POINT')
        rgba=np.ones((len(c),4),np.float32)
        rgba[:,:3]=c
        color.data.foreach_set('color',rgba.ravel())
    mesh.update()
    if weld:
        bm=bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.00075)
        if label.startswith('Glove'):
            borders=[e for e in bm.edges if e.is_boundary]
            if borders:bmesh.ops.holes_fill(bm,edges=borders,sides=0)
            print('EDGE CHECK',label,len(borders),sum(e.is_boundary for e in bm.edges))
        bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
        bm.to_mesh(mesh)
        bm.free()
    if smooth:mesh.polygons.foreach_set('use_smooth',np.ones(len(mesh.polygons),np.bool_))
    mesh.materials.append(mat)
    obj=bpy.data.objects.new(label,mesh)
    bpy.context.collection.objects.link(obj)
    return obj
def waterTight(obj,res):
    bpy.context.view_layer.objects.active=obj
    obj.select_set(True)
    obj.data.remesh_voxel_size=res
    obj.data.remesh_voxel_adaptivity=.04
    obj.data.use_remesh_preserve_volume=True
    obj.data.use_remesh_preserve_attributes=True
    bpy.ops.object.voxel_remesh()
    obj.data.polygons.foreach_set('use_smooth',np.ones(len(obj.data.polygons),np.bool_))
    mod=obj.modifiers.new('webs | fairing','SMOOTH')
    mod.factor=.82
    mod.iterations=6
    obj.select_set(False)
def geometry(frame,detail):
    groups=defaultdict(list)
    import urban
    town=urban.Infill(frame)
    parts=[]
    for o in frame.obj:
        if o.mat<0:continue
        p,f,q=frame.geometry(o)
        kind,col=materials.appearance(o,q)
        if o.name=='box' and o.mat in (14,15,55,51,32,33):town.add(o)
        # Keep each hand separate for metacarpal remeshing.
        if kind=='Glove':
            kind+=str(int(o.kind>=int(frame.cam[35])+7 or (o.kind==int(frame.cam[35]) and np.linalg.det(o.affine()[:3])<0)))
        chunks(groups,kind,p,f,col)
    for key,bits in groups.items():
        tag='Glove' if key.startswith('Glove') else key
        p,f,c=(np.concatenate(chunk,axis=0) for chunk in zip(*bits))
        material=materials.make(tag)
        welded=tag in ('Helmet','Glove','Suit','Plate','Eyes','Hide','Horn','Jaw','Enamel','Timer')
        obj=newmesh(key,material,p,f,c,welded,welded)
        parts.append(obj)
        if tag=='Glove' and detail>0:
            waterTight(obj,.019 if detail>=2 else .041)
        if tag in ('Helmet','Suit','Eyes','Timer') and detail>0:
            mod=obj.modifiers.new('surface | fairing','SMOOTH')
            mod.factor=.337 if tag=='Suit' else .204
            mod.iterations=3 if tag=='Suit' else 2
            if detail>=2:
                mod=obj.modifiers.new('curvature refinement','SUBSURF')
                mod.render_levels=1
                mod.levels=1
        if tag in ('Suit','Glove','Helmet'):
            print('MESH',key,len(obj.data.vertices),len(obj.data.polygons),flush=True)
    town.finish()
    return parts
def camera(frame,w):
    a=frame.cam
    d=bpy.data.cameras.new('Lens')
    cam=bpy.data.objects.new('Shot camera',d)
    bpy.context.collection.objects.link(cam)
    d.sensor_fit='HORIZONTAL'
    d.sensor_width=36
    d.lens=36*.5625/(2*math.tan(math.radians(float(a[12])*.5)))
    d.clip_start=.05
    d.clip_end=2300
    d.shift_x=-float(a[13])
    d.shift_y=float(a[14])*.5625
    M=Matrix((vec(a[3:6]),vec(a[6:9]),-vec(a[9:12]))).transposed().to_4x4()
    M.translation=vec(a[:3])
    cam.matrix_world=M
    bpy.context.scene.camera=cam
    if a[25]>0:
        d.dof.use_dof=True
        d.dof.focus_distance=float(a[24])
        d.dof.aperture_fstop=max(.27,min(12,.81*d.lens*d.lens/(max(.11,float(a[24]))*float(a[25])*20250)))
        d.dof.aperture_blades=9
    return cam
def newlight(name,kind,xyz,energy,tint=(1,1,1),aim=(0,22,0)):
    light=bpy.data.lights.new(name,kind)
    light.energy=energy
    light.color=tint
    o=bpy.data.objects.new(name,light)
    bpy.context.collection.objects.link(o)
    o.location=vec(xyz)
    o.rotation_euler=(vec(aim)-o.location).to_track_quat('-Z','Y').to_euler()
    return light
def daylight(frame):
    sc=bpy.context.scene
    world=bpy.data.worlds.new('High clear sky / Tokyo')
    sc.world=world
    if world.node_tree is None:world.use_nodes=True
    n=world.node_tree
    n.nodes.clear()
    a=n.nodes.new('ShaderNodeOutputWorld')
    a.location=(360,0)
    b=n.nodes.new('ShaderNodeBackground')
    b.location=(130,0)
    sky=n.nodes.new('ShaderNodeTexSky')
    sky.location=(-180,0)
    d=vec(frame.cam[15:18])
    sky.sun_disc=True
    sky.sun_size=math.radians(2.82)
    sky.sun_intensity=.0168
    sky.sun_elevation=math.asin(d.z)
    sky.sun_rotation=math.atan2(d.y,d.x)-math.pi*.5
    if hasattr(sky,'aerosol_density'):sky.aerosol_density=1.51
    elif hasattr(sky,'dust_density'):sky.dust_density=1.51
    b.inputs['Strength'].default_value=.167
    n.links.new(sky.outputs[0],b.inputs['Color'])
    n.links.new(b.outputs[0],a.inputs[0])
    key=newlight('Sun through haze','SUN',frame.cam[15:18]*100,5.1,(1.,.881,.778),(0,0,0))
    key.angle=math.radians(1.14)
    if frame.cam[20]>.05:
        lamp=newlight('Ion discharge','POINT',frame.cam[21:24],7200*float(frame.cam[20]),(.036,1.,.612))
        lamp.shadow_soft_size=2.53
    for name,xyz,energy,color,w,h in [
        ('Cloud reflection',(-23,48,32),2560,(.71,.82,1.),12,19),
        ('Pavement bounce',(8,6,29),3217,(.975,.939,.878),18,7),
        ('Reflected sun',(23,39,2),16884,(1.,.898,.736),3.02,12.6),
        ('Building rim',(17,26,-14),6598,(.869,.948,1.),.94,12.2),
        ('Horizon bounce',(-27,9,-18),3800,(.603,.731,1.),15,6)]:
        light=newlight(name,'AREA',xyz,energy,color,(0,31,0))
        light.shape='RECTANGLE'
        light.size=w
        light.size_y=h
