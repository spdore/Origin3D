#pragma once
#include "scene.h"
#include <limits>
// Independent reference raster test. World-space ray/triangle intersection
// uses the same indexed geometry, with no GPU clipping or depth sampling.
struct SurfaceHit{
 V point{},normal{};
 float z=1e5f,u=0,v=0;
 int material=-1;
 int shape=-1,instance=-1,triangle=-1;
};
inline SurfaceHit trace(const Batch&batch,const Camera&cam,float x,float y){
 V d=cam.ray(x,y);
 float cosine=dot(d,cam.forward());
 SurfaceHit hit;
 for(size_t slot=0;slot<batch.shapes.size();slot++){
 if(int(slot)==batch.plume)continue;
 const auto&shape=batch.shapes[slot];
 for(size_t j=0;j<batch.items[slot].size();j++){
 auto&o=batch.items[slot][j];
 T object{o.x.a,o.y.a,o.z.a,o.o.a};
 V q0=cross(object.y,object.z),q1=cross(object.z,object.x),q2=cross(object.x,object.y);
 float det=dot(object.x,q0);if(abs(det)<1e-14f)continue;
 auto inverse=[&](V v){return V{dot(v,q0),dot(v,q1),dot(v,q2)}/det;};
 V from=inverse(cam.eye-o.o.a),ray=inverse(d);
 for(unsigned k=0;k<shape.count;k+=3){
 auto i=[&](int n)->const Vertex&{return batch.vertices[batch.indices[shape.first+k+n]];};
 const auto&a=i(0);const auto&b=i(1);const auto&c=i(2);
 V e=b.p-a.p,f=c.p-a.p,r=from-a.p;
 V p=cross(ray,f);float divisor=dot(e,p);
 if(abs(divisor)<1e-12f)continue;
 float t=dot(r,p)/divisor;
 if(t<0||t>1)continue;
 V q=cross(r,e);float s=dot(ray,q)/divisor;
 if(s<0||s+t>1)continue;
 float distance=dot(f,q)/divisor,z=distance*cosine;
 if(z<.06f||z>1000||z>=hit.z)continue;
 float m=1-t-s;
 hit.z=z;hit.point=cam.eye+d*distance;
 V n=a.n*m+b.n*t+c.n*s;
 hit.normal=unit((q0*n.x+q1*n.y+q2*n.z)/det);
 hit.u=a.u*m+b.u*t+c.u*s;hit.v=a.v*m+b.v*t+c.v*s;
 hit.shape=int(slot);hit.instance=int(j);hit.triangle=k/3;hit.material=int(o.o.w);
 }
 }}
 return hit;
}
