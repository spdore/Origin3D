import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from bridge import Frame
import numpy as np
for t in [2141,2158,2175,2198]:
    f=Frame(t)
    cam=f.cam
    print('TIME',t)
    for o in f.obj:
        if o.name not in ('articulated finger','sculpted thenar and metacarpals'):continue
        p,_,q=f.geometry(o)
        delta=p.mean(axis=0)-cam[:3]
        if np.dot(delta,cam[9:12])>22: continue
        v=q[:,7]
        m=[]
        for y in ([.16,.45,.69,.90] if 'finger' in o.name else [.1,.25,.72,.86]):
            k=v[np.argmin(abs(v-y))]
            center=p[v==k].mean(axis=0)-cam[:3]
            z=np.dot(center,cam[9:12])
            scale=270/np.tan(np.radians(cam[12]*.5))/z
            p1=np.dot(center,cam[3:6])*scale+960*(.5+cam[13])
            p2=540*(.5+cam[14])-np.dot(center,cam[6:9])*scale
            m.append('%d,%d/%.1f'%(p1,p2,z))
        print(o.kind, *m)
