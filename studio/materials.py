"""Shading of deposited metal, coloured lacquer, opal, masonry and organic skin."""
import bpy
import numpy as np
from bridge import smooth as s
import math

class Graph:
    def __init__(self,name):
        m=self.mat=bpy.data.materials.new(name)
        self.tree=m.node_tree
        if self.tree is None:
            m.use_nodes=True
            self.tree=m.node_tree
        self.tree.nodes.clear()
        out=self.node('OutputMaterial',830,50)
        self.b=self.node('BsdfPrincipled',460,40)
        self.link(self.b.outputs[0],out.inputs['Surface'])
    def node(self,kind,x,y):
        a=self.tree.nodes.new('ShaderNode'+kind)
        a.location=(x,y)
        return a
    def link(self,source,dest):
        self.tree.links.new(source,dest)
    def set(self,key,v):
        sock=self.b.inputs[key]
        if hasattr(v,'node'): self.link(v,sock)
        else: sock.default_value=v
    def attr(self,name):
        a=self.node('Attribute',-850,380)
        a.attribute_name=name
        return a.outputs['Color']
    def noise(self,p,scale,detail,x,y):
        n=self.node('TexNoise',x,y)
        n.inputs['Scale'].default_value=scale
        n.inputs['Detail'].default_value=detail
        n.inputs['Roughness'].default_value=.597
        self.link(p,n.inputs[0])
        return n.outputs[0]
    def remap(self,fac,a,b,x,y):
        n=self.node('MapRange',x,y)
        self.link(fac,n.inputs[0])
        n.inputs['From Min'].default_value=.244
        n.inputs['From Max'].default_value=.756
        n.inputs['To Min'].default_value=a
        n.inputs['To Max'].default_value=b
        return n.outputs[0]
    def bump(self,signal,strength,distance,x,y,base=None):
        n=self.node('Bump',x,y)
        n.inputs['Strength'].default_value=strength
        n.inputs['Distance'].default_value=distance
        self.link(signal,n.inputs['Height'])
        if base:self.link(base,n.inputs['Normal'])
        return n.outputs[0]
def rgba(a):
    return (*a,1)
def simple(name,col,metal,rough,coat=0.,emissive=0.,glass=0.):
    g=Graph(name)
    g.set('Base Color',rgba(col))
    g.set('Metallic',metal)
    g.set('Roughness',rough)
    if coat:
        g.set('Coat Weight',coat)
        g.set('Coat Roughness',.157)
    if glass:g.set('Transmission Weight',glass)
    if emissive:
        g.set('Emission Color',rgba(col))
        g.set('Emission Strength',emissive)
    return g.mat
def make(name):
    g=Graph(name)
    p=g.node('TexCoord',-1340,-65).outputs['Object']
    rgb=g.attr('Finish')
    if name=='Suit':
        bw=g.node('RGBToBW',-512,361)
        g.link(rgb,bw.inputs[0])
        n=g.node('ValToRGB',-231,410)
        n.color_ramp.elements[0].position=.168
        n.color_ramp.elements[1].position=.188
        n.color_ramp.elements[0].color=(.206,.022,.043,1.)
        n.color_ramp.elements[1].color=(.217,.245,.261,1.)
        g.link(bw.outputs[0],n.inputs[0])
        rgb=n.outputs[0]
    g.set('Base Color',rgb)
    if name in ('Suit','Helmet','Glove','Plate'):
        macro=g.noise(p,1.75,4.8,-970,-63)
        fine=g.noise(p,54,2.4,-950,-443)
        face=name=='Helmet'
        glove=name=='Glove'
        g.set('Metallic',.734 if face else .742 if not glove else .796)
        g.set('Coat Weight',.124 if face else .221)
        g.set('Coat Roughness',.114 if face else .146)
        g.set('Roughness',g.remap(macro,.293 if face else .226,.425 if face else .376,-405,79))
        lower=g.bump(macro,.218,.041 if face else .074,-461,-284)
        micro=g.bump(fine,.164,.00093,-141,-331,lower)
        g.set('Normal',micro)
        g.set('Coat Normal',lower)
        g.set('Anisotropic',.145)
        g.set('IOR',1.48)
    elif name in ('Eyes','Timer'):
        t=name=='Timer'
        micro=g.noise(p,60,3,-900,-284)
        g.set('Emission Color',rgb)
        g.set('Emission Strength',g.remap(micro,1.72 if t else 4.71,2.643 if t else 8.162,-362,89))
        g.set('Roughness',.21)
        g.set('Specular IOR Level',.21)
        g.set('Coat Weight',.39)
        g.set('Coat Roughness',.173)
        g.set('Normal',g.bump(micro,.1,.002,-225,-314))
    elif name in ('Hide','Horn','Jaw','Enamel'):
        sculpt=g.noise(p,2.13,6,-845,-459)
        grain=g.noise(p,14,4,-850,-810)
        n=g.node('TexVoronoi',-1130,70)
        n.feature='DISTANCE_TO_EDGE'
        n.inputs['Scale'].default_value=6.85 if name=='Hide' else 11.43
        g.link(p,n.inputs[0])
        crease=g.remap(n.outputs[0],0,1,-770,-51)
        crease.node.inputs['From Min'].default_value=.007
        crease.node.inputs['From Max'].default_value=.127
        folds=g.bump(sculpt,.52,.134,-527,-420)
        scales=g.bump(crease,.57,.014,-242,-288,folds)
        g.set('Normal',g.bump(grain,.37,.009,69,-428,scales))
        g.set('Roughness',g.remap(grain,.251,.587,-225,167))
        g.set('Coat Weight',.318 if name=='Jaw' else .145)
        g.set('Coat Roughness',.319)
    elif name=='Glass':
        g.set('Coat Weight',.437)
        g.set('Coat Roughness',.068)
        g.set('Metallic',.623)
        g.set('Roughness',.143)
    elif name=='Chrome':
        g.set('Metallic',.9)
        g.set('Roughness',.204)
    elif name=='Lights':
        g.set('Emission Color',rgb)
        g.set('Emission Strength',2.14)
    elif name in ('Concrete','Asphalt'):
        n=g.noise(p,3.18,5,-1010,-151)
        g.set('Normal',g.bump(n,.56,.032,-267,-246))
        g.set('Roughness',g.remap(n,.399,.948,-311,41))
    else:g.set('Roughness',.572)
    return g.mat

def appearance(o,q):
    v=q[:,7]
    t=(q[:,6]-.5)*6.2831853
    a=abs(np.sin(t))
    x,y,z=q[:,0],q[:,1],q[:,2]
    m=o.mat
    c=np.array(o.tint,np.float32)
    if m==27:
        d=abs(x)
        h=(y+.879+.152*x*x-.011*np.exp(-x*x*69))/(.31+.69*np.sqrt(np.clip(1-d*d*1.137,0,1)))
        split=(1-s(.044,.091,abs(h+.007)))*(1-s(.701,.87,d))*s(1.4,1.75,z)
        crease=.281*np.exp(-h*h*31)*(1-s(.701,.87,d))*s(1.4,1.75,z)
        return 'Helmet',(1-.981*split)[:,None]*(1-crease)[:,None]*[.191,.234,.278]
    if m in (2,3,44,45,49):
        mask=np.ones(len(v))
        if m==3:
            lower=.578+.047*a**.72+.038*s(.62,.963,a)
            top=.594+.72*a**1.215
            mask=s(lower-.092,lower+.092,v)*(1-s(top-.113,top+.113,v))
            mask=np.maximum(mask,1-s(-.022+.19*a,.166+.19*a,v))
            mask=np.maximum(mask,(1-s(.009,.033,a))*s(.66,.72,v))
            mask=np.maximum(mask,s(.811,.889,v)*s(.41,.652,a))
            mask=np.maximum(mask,s(.818,.883,v)*s(.098,.136,a)*s(.931,1.045,v))
            mask*=1-s(.886,.96,v)*.478*np.exp(-(abs(x)-.456-.155*(v-1)*14.7)**2*14)
            mask*=1-s(.775,.932,a)*s(.721,.806,v)*(1-s(.845,.924,v))
            mask=np.maximum(mask,(abs(t)>1.57)*(1-s(.09,.131,a)))
        if m==44:
            b=-np.sin(t)*o.seed
            mask=s(.125,.189,v-.062*b)*(1-s(.202,.277,v-.193*b))*s(-.59,-.35,b)
            mask=np.maximum(mask,s(.101,.167,v)*s(.531,.68,b)*s(.692,.561,v))
            mask=np.maximum(mask,s(.487,.508,v-.042*b)*s(-.087,.136,b)*(1-s(.563,.592,v-.32*b)))
            wedge=s(.315,.848,abs(np.cos(t)))*s(.025,.091,.143-v)
            u=s(.012,.104,v)
            mask=np.maximum(mask,wedge)*u+(1-u)*(1-s(3.36,4.41,abs(x)))*s(9.32,10.11,y)*(1-s(12.34,13.46,y))
        if m==45:
            mantle=.185+.048*np.cos(t*2)+.092*np.maximum(0.,-o.seed*np.sin(t))
            mask=1-s(mantle-.041,mantle+.041,v)
        r=mask[:,None]
        return 'Suit',((1-r)*[.31,.342,.36]+r*[.278,.019,.039])*(1-.27*s(.869,1.12,v)[:,None])
    if m==1:
        return ('Glove' if o.name in ('articulated finger','sculpted thenar and metacarpals') else 'Plate'),c*[.217,.234,.237]
    if m==6:
        return 'Eyes',(1-s(.54,1.057,v)*.81)[:,None]*[1.,.704,.231]
    if m==7:
        fac=.164+.897*np.power(np.maximum(0.,np.sin(v*1.571)),.984)
        detail=.89+.144*np.sin(t*42.0+v*2.87)*np.sin(v*45.97)
        return 'Timer',fac[:,None]*detail[:,None]*[.018,.824,.619]
    if m in (9,):return 'Jaw',c*[.103,.008,.013]
    if m in (10,31):return 'Hide',c*[.115,.091,.084]
    if m in (30,47):return 'Horn',c*[.056,.054,.062]
    if m==11:return 'Enamel',c*[.641,.523,.397]
    if m in (12,25,37,40):return 'Lights',c
    if m==38:return 'Chrome',c*[.288,.339,.373]
    if m==8:return 'Rubber',[.006,.007,.01]
    if m in (16,42):return 'Asphalt',c*[.093,.096,.103]
    if m==17:return 'Concrete',[.681,.661,.655]
    if m in (14,32,33,50,51):return 'Glass',c*[.183,.245,.338]
    if m in (13,15):return 'Concrete',c*.519
    if m in (18,41,52,54,55):return 'Paint',c
    return 'Paint',c*.268
