#pragma once
#include "beast.h"

// Smooth corrections fitted against the posed meshes. Evaluate these at
// exposure time, just like the original motion, including between frames.
namespace throwMotion {
template<int N> struct Key{int frame;float values[N];};
#include "throw_keys.h"
template<int N,size_t M>
inline void evaluate(float f,const Key<N>(&track)[M],float(&result)[N],bool easeIn=true){
 if(f<track[0].frame)return;
 if(f>=track[M-1].frame){
  copy_n(track[M-1].values,N,result);
  return;
 }
 auto q=upper_bound(begin(track),end(track),f,[](float t,const Key<N>&k){return t<k.frame;});
 auto p=q-1,a=p==begin(track)?p:p-1,b=q+1;
 float h=float(q->frame-p->frame),r=(f-p->frame)/h;
 for(int i=0;i<N;i++){
  float u=p->values[i],v=q->values[i];
  float m0=easeIn&&p==a?0:(v-a->values[i])*h/(q->frame-a->frame);
  float m1=b==end(track)?0:(b->values[i]-u)*h/(b->frame-p->frame);
  result[i]=mix(u,v,smooth(r))+(m0*(1-r)-m1*r)*r*(1-r);
 }
}
struct Pose{V offset;Beast::Contact joints;};
inline Pose sample(float f){
 float value[11]{},rise[1]{},tail[1]{};
 evaluate(f,throwKeys,value,false);
 evaluate(f,riseKeys,rise);
 evaluate(f,tailKeys,tail);
 Pose p{};
 p.offset={value[0],value[1]+rise[0],value[2]};
 for(int i=0;i<2;i++){
  auto v=value+3+4*i;
  p.joints.arm[i]={v[0],v[1],v[2],v[3]};
 }
 evaluate(f,legKeys,p.joints.leg);
 p.joints.tailPitch=tail[0];
 p.joints.nod=24.5f*s(3413,3428,f)*s(3449,3430,f);
 return p;
}
// Conservative ground footprints over the whole shot. Place the static
// fragments once relative to these paths, never move them as a foot passes.
inline bool clearLanding(V p,float r){
 auto inside=[&](float x,float z,float radius){
  float h=radius+1.55f*r;
  return (p.x-x)*(p.x-x)+(p.z-z)*(p.z-z)<h*h;
 };
 // The planted foot sweeps a wide arc as the torso turns.
 float x=p.x-5.4f,z=(p.z-2.5f)*1.18f;
 if(abs(sqrtf(x*x+z*z)-15.1f)<3.25f+1.55f*r)return false;
 if(inside(.4f,5.5f,5.5f)||inside(5,0,3.8f)||inside(11,3,3.6f))return false;
 // Horn tip, rolling back, parked cars and signal.
 if(inside(-10.4f,16.6f,3.1f)||inside(-5,13,2.75f))return false;
 if(inside(clamp(p.x,-5.f,11.f),11.25f,2.f))return false;
 if(inside(-8,37,8.1f)||inside(-1,41,6.9f)||inside(5.7f,38,3.2f)||inside(-12,42,3))return false;
 return true;
}
}
