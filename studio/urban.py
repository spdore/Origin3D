"""Architectural detail and occlusion geometry. No external resources."""
import numpy as np
import math
import bpy
from collections import defaultdict
import materials
from surface import newmesh

class Panels:
    def __init__(self):
        self.parts=defaultdict(list)
        self.rng=np.random.default_rng(71120)
    def rectangles(self,kind,origin,right,up,col):
        o=np.asarray(origin,dtype=np.float32).reshape(-1,3)
        a,b=np.broadcast_to(right,o.shape),np.broadcast_to(up,o.shape)
        rgb=np.broadcast_to(col,o.shape)
        p=np.stack([o-a-b,o+a-b,o+a+b,o-a+b],1)
        self.parts[kind].append((p.reshape(-1,3),np.repeat(rgb,4,axis=0)))
    def finish(self):
        for key,items in self.parts.items():
            p,c=[np.concatenate(x) for x in zip(*items)]
            f=np.arange(len(p),dtype=np.int32).reshape(-1,4)
            m=materials.make(key)
            obj=newmesh('City | '+key,m,p,f,c,False,False)
            print('PANES',len(f),key)
    def side(self,center,r,t,n,w,h,near,glazed):
        rng=self.rng
        rows=max(1,int(round(h/(2.73 if near else 3.25))))
        cols=max(2,int(round(w/(1.12 if near and glazed else 1.79 if near else 2.36))))
        height=h/rows
        width=w/cols
        A=width*.5*r
        B=height*.5*t
        y,x=np.mgrid[0:rows,0:cols].reshape(2,-1)
        C=center+np.outer((x+.5)*width-w*.5,r)+np.outer((y+.5)*height-h*.5,t)
        seed=rng.random()
        c=rng.uniform(.04,.29)
        tint=np.array([.712,.807,1.061])
        wall=np.array([1,.982,.96])*c
        self.rectangles('Concrete',center+n*.018,r*w*.5,t*h*.5,wall)
        k=rng.random((len(y),1))
        perrow=rng.random((rows,1))[y]
        noise=rng.random((len(y),1))
        brightness=.41+.59*perrow+.15*k+.54*(noise>.961)
        hue=tint*brightness*(.121+.117*seed)
        if glazed:
            a=.937
            b=.831 if near else .761
        else:
            a=.63 if near else .793
            b=.524 if near else .611
        # Subdegree pane tilt breaks the reflected highlight at mullions.
        axis=A+np.outer((noise[:,0]-.5)*.0146,n)
        self.rectangles('Glass',C+.044*n,axis*a,B*b,hue)
        block=(k[:,0]>.764)&(noise[:,0]>.43)
        if np.any(block):
            drop=.1+.39*noise[block]
            self.rectangles('Concrete',C[block]+.065*n+B*b*(1-drop),A*a,drop*B*b,np.array([.33,.357,.374])*(.61+.4*k[block]))
        if near:
            paint=np.array([.441,.424,.412])*(.397+.619*seed)
            self.rectangles('Chrome',C+A*a+n*.097,r*.022,B,paint)
            self.rectangles('Concrete',C+B*b+n*.086,A,t*.026,paint)
            self.rectangles('Chrome',C-B*b+n*.136,A,n*.116,paint*.8)
            if glazed:
                self.rectangles('Chrome',C+A*.954+n*.168,n*.126,B,paint*.731)
                self.rectangles('Chrome',C-B*.436+n*.088,A,t*.017,paint)
                self.rectangles('Concrete',C-B*.919+n*.082,A,t*.107,paint*.467)
                k=(x%7==0)
                self.rectangles('Concrete',C[k]-A+.139*n,.061*r,B,paint*.793)
        lights=(noise[:,0]>.978)&(k.reshape(-1) if k.dtype==np.bool_ else np.ones(len(y),bool))
        if np.any(lights):
            self.rectangles('Lights',C[lights]+.092*n+B*.238,A*.531,.027*t,[.828,.709,.563])
class Infill(Panels):
    def __init__(self,frame):
        Panels.__init__(self)
        self.frame=frame
    def add(self,o):
        a=o.affine().astype(float)
        sizes=np.linalg.norm(a[:3],axis=1)
        if sizes[1]<4.15 or min(sizes[0],sizes[2])<1.72:return
        u,v,z=a[:3]/sizes[:,None]
        for s in (-1.,1.):
            self.side(a[3]+s*a[2],s*u,v,s*z,2*sizes[0],2*sizes[1],True,o.mat==14)
            self.side(a[3]+s*a[0],-s*z,v,s*u,2*sizes[2],2*sizes[1],True,o.mat==14)
    def finish(self):
        if not self.frame.study and 1950<=self.frame.frame<2210:
            # The off-camera blocks cast real shadows and appear in reflections.
            for i in range(24):
                ang=(i+.284)*math.tau/24
                d=np.array([math.cos(ang),0,math.sin(ang)])
                r=np.array([-d[2],0,d[0]])
                t=np.array([0.,1.,0.])
                radius=self.rng.uniform(57,108)
                height=self.rng.uniform(37,83) if d[2]>.13 else self.rng.uniform(16,43)
                if d[0]>.14 and d[2]<.13:height*=.591
                w=radius*.2857
                c=d*radius+t*height*.5
                self.side(c,r,t,-d,w,height,False,i%3!=1)
                self.rectangles('Concrete',c+.23*d,r*w*.5,t*height*.5,[.18,.175,.167])
                self.rectangles('Asphalt',c+t*height*.5+d*8,r*w*.5,d*8,[.16,.15,.13])
                for s in [-1.,1.]:
                    self.rectangles('Concrete',c+r*(s*w*.5)+d*8,d*8,t*height*.5,[.103,.09,.074])
        super().finish()

