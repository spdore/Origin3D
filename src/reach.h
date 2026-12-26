#pragma once
#include "hand.h"
namespace Reach {
using Chain=Fingers::Chain;
// A joint-angle rig, expressed as a three-dimensional wrist, camera-relative
// orientation, anatomically constrained flexion and finger abduction.
struct KeyPose {
 float time;
 V wrist,rotation,elbow;
 float size,cup;
 Fingers::Angles finger[5];
};
#include "reach_keys.h"
inline float weight(float f){
#ifdef CALIBRATE_REACH
 return 0;
#else
 return f<2210?s(2109,2130,f):0;
#endif
}
inline KeyPose sample(float f){
 int n=int(std::size(anchor)),k=0;while(k<n-2&&f>anchor[k+1].time)k++;
 auto&a=anchor[max(0,k-1)],&b=anchor[k],&c=anchor[k+1],&d=anchor[min(n-1,k+2)];
 float h=c.time-b.time,t=ramp(b.time,c.time,f);
 auto val=[&](auto v,auto w,auto x,auto y){
 auto u=(x-v)*(h/(c.time-a.time)),q=(y-w)*(h/(d.time-b.time));
 return mix(w,x,smooth(t))+t*(1-t)*((1-t)*u-t*q);};
 auto member=[&](auto m){return val(a.*m,b.*m,c.*m,d.*m);};
 KeyPose r{f,member(&KeyPose::wrist),member(&KeyPose::rotation),member(&KeyPose::elbow),member(&KeyPose::size),member(&KeyPose::cup)};
 for(int i=0;i<5;i++)for(int j=0;j<4;j++)r.finger[i][j]=val(a.finger[i][j],b.finger[i][j],c.finger[i][j],d.finger[i][j]);
 return r;}
inline T palm(const KeyPose&k,const Camera&c){
 auto r=k.rotation;
 return T{c.right(),c.up(),-c.forward(),k.wrist}*rz(r.z)*ry(r.y)*rx(r.x)*scale(k.size);}
inline void deform(const KeyPose&k,Chain*p){
 for(int j=0;j<5;j++)p[j]=Fingers::chain(j,-1,k.finger[j],1,k.cup);}
inline void merge(const KeyPose&k,Chain*p,float w){
 Chain target[5];deform(k,target);
 for(int j=0;j<5;j++){
 auto&a=p[j],&b=target[j];
 a={mix(a.a,b.a,w),mix(a.c,b.c,w),mix(a.d,b.d,w),mix(a.e,b.e,w)};}}
}
