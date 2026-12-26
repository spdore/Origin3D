"""Borrow the current posed geometry from the native C++ scene."""
import ctypes as ct
from pathlib import Path
import sys
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
F=ct.c_float
I=ct.c_int32
class Draw(ct.Structure):
    _fields_=[(x,I) for x in ('kind','mat','start','count','first','triangles')]+[
        ('tag',ct.c_char_p),('basis',F*12),('tint',F*3),('seed',F)]
    @property
    def name(self):
        return self.tag.decode('utf8','replace')
    def affine(self):
        return np.ctypeslib.as_array(self.basis).reshape(4,3)
class Frame:
    def __init__(self,time,study=0,orbit=0,key=0):
        library = ROOT / 'bin' / ('libOriginBridge.so' if sys.platform == 'linux' else 'OriginBridge.dll')
        self.D=d=ct.CDLL(str(library))
        d.sceneAt.argtypes=[F,I,F,F]
        d.sceneAt.restype=I
        d.sceneObjects.restype=ct.POINTER(Draw)
        d.cameraData.restype=d.vertexData.restype=ct.POINTER(F)
        d.indexData.restype=ct.POINTER(I)
        size=d.sceneAt(time,study,orbit,key)
        if size<1:raise RuntimeError('scene not available')
        self.frame=time
        self.cam=np.ctypeslib.as_array(d.cameraData(),shape=(38,)).copy()
        a,b=map(int,self.cam[32:34])
        self.vertices=np.ctypeslib.as_array(d.vertexData(),shape=(a,8))
        self.indices=np.ctypeslib.as_array(d.indexData(),shape=(b//3,3))
        self.obj=d.sceneObjects()[:size]
        self.study=study
    def local(self,o):
        point=self.vertices[o.start:o.start+o.count]
        face=self.indices[o.first//3:o.first//3+o.triangles]-o.start
        return point,face
    def geometry(self,o):
        q,f=self.local(o)
        a=o.affine()
        ps=q[:,:3]
        if o.mat==27:
            ps=ps.copy()
            x,y,z=ps.T
            w=smooth(1.11,1.89,z)*smooth(1.19,.71,abs(x))
            drop=.226*o.seed*w*smooth(.065,-.082,y+.879+.152*x*x)
            ps[:,1]-=drop
            ps[:,2]-=.172*drop
        p=ps@a[:3]+a[3]
        if np.linalg.det(a[:3])<0: f=f[:,::-1].copy()
        return p,f,q
def smooth(a,b,t):
    u=np.clip((t-a)/(b-a),0.,1.)
    return u*u*(3.-2.*u)
if __name__=='__main__':
    from collections import Counter
    frame=Frame(2175)
    print(frame.cam)
    print(Counter((x.kind,x.name,x.mat) for x in frame.obj))
    print(sum(x.triangles for x in frame.obj))
