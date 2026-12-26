"""A photographic response evaluated on radiance from the camera.
All depth and flare coordinates come from the reconstructed scene.
"""
import bpy
import math
import numpy as np

def build(scene,frame):
    t=bpy.data.node_groups.new('Digital negative','CompositorNodeTree')
    scene.compositing_node_group=t
    t.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
    scene.view_layers[0].use_pass_mist=True
    fog=scene.world.mist_settings
    fog.start=6.8
    fog.depth=502
    fog.falloff='LINEAR'
    def node(n,x,y):
        b=t.nodes.new(n)
        b.location=(x,y)
        return b
    def inlet(k,v):
        if hasattr(v,'node'):t.links.new(v,k)
        else:k.default_value=v
    def mix(a,b,f,typ,x,y):
        n=node('ShaderNodeMix',x,y)
        n.data_type='RGBA'
        n.blend_type=typ
        inlet(n.inputs[0],f)
        inlet(n.inputs[6],a)
        inlet(n.inputs[7],b)
        return n.outputs[2]
    def glare(a,typ,strength,cut,size,x):
        n=node('CompositorNodeGlare',x,110)
        n.inputs['Type'].default_value=typ
        n.inputs['Quality'].default_value='Medium'
        n.inputs['Threshold'].default_value=cut
        n.inputs['Strength'].default_value=strength
        n.inputs['Size'].default_value=size
        n.inputs['Clamp'].default_value=True
        n.inputs['Maximum'].default_value=27
        inlet(n.inputs[0],a)
        return n.outputs['Image']
    rl=node('CompositorNodeRLayers',-1280,90)
    raw=rl.outputs['Image']
    defocus=rl.outputs.get('Mist')
    if not defocus:
        raise RuntimeError('Mist pass missing')
    amount=node('ShaderNodeMath',-1000,-310)
    amount.operation='MINIMUM'
    amount.inputs[1].default_value=.176
    inlet(amount.inputs[0],defocus)
    a=mix(raw,(.487,.587,.791,1),amount.outputs[0],'MIX',-759,60)
    def softSource(a,u,v,wx,wy,k,tint,x):
        e=node('CompositorNodeEllipseMask',x,-625)
        e.inputs['Position'].default_value=(u,1-v)
        e.inputs['Size'].default_value=(.82*wx,.82*wy)
        blur=node('CompositorNodeBlur',x,-236)
        blur.inputs['Size'].default_value=(wx*scene.render.resolution_x,wy*scene.render.resolution_y)
        inlet(blur.inputs[0],e.outputs[0])
        return mix(a,tuple(k*m for m in tint)+(1.,),blur.outputs[0],'ADD',x,110)
    c=frame.cam
    if c[30]>.001:
        offset=c[27:30]-c[0:3]
        z=np.dot(offset,c[9:12])
        if z>0:
            g=.5/math.tan(math.radians(c[12]/2))/z
            u=.5+c[13]+g*.5625*np.dot(offset,c[3:6])
            v=.5+c[14]-g*np.dot(offset,c[6:9])
            a=softSource(a,u+.316,v+.091,.454,.584,c[30]*.447,(1.45,1.162,1.106),-484)
            a=softSource(a,u,v,.114,.155,c[30]*.288,(.672,.794,1),-226)
    a=glare(a,'Bloom',.183,.92,.32,72)
    a=glare(a,'Fog Glow',.374,1.29,.263,344)
    d=node('CompositorNodeLensdist',601,110)
    d.inputs['Dispersion'].default_value=.0062
    d.inputs['Distortion'].default_value=.00085
    d.inputs['Fit'].default_value=True
    inlet(d.inputs[0],a)
    out=node('NodeGroupOutput',887,117)
    inlet(out.inputs[0],d.outputs[0])
