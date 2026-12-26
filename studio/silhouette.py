import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from bridge import Frame
import numpy as np
for t in [2106,2118,2141,2158,2175,2198]:
    f=Frame(t)
    cam=f.cam
    print('K',t,*cam[:15])
    def uv(pos):
        center=pos-cam[:3]
        z=np.dot(center,cam[9:12])
        scale=270/np.tan(np.radians(cam[12]*.5))/z
        p1=np.dot(center,cam[3:6])*scale+960*(.5+cam[13])
        p2=540*(.5+cam[14])-np.dot(center,cam[6:9])*scale
        return "%d,%d/%.1f"%(p1,p2,z)
    for o in f.obj:
        if o.kind!=int(cam[36])+1:continue
        p,_,q=f.geometry(o)
        v=q[:,7]
        m=[]
        for y in [.21,.39,.546,.68,.949]:
            k=v[np.argmin(abs(v-y))]
            m.append(uv(p[v==k].mean(axis=0)))
        print(t,*m)
