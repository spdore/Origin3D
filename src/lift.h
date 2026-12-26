#pragma once
#include "geometry.h"
namespace Lift {
struct State{
 float time;V eye;
 float yaw,pitch,zoom,roll;
 V turn;
 float height;
 Camera view()const{
 float c=cosf(pitch*rad);
 V ray={c*sinf(yaw*rad),sinf(pitch*rad),-c*cosf(yaw*rad)};
 return Camera{eye,eye+ray*21,2*atanf(162.f/zoom)/rad,roll};}
};
inline bool solveShot(float f){return f>=1950&&f<2106;}
#ifndef FIT_LIFT
#include "lift_keys.h"
template<class Getter>V interpolate(float f,Getter sample){
 int last=int(size(poses))-1,j=0;while(j<last-1&&f>poses[j+1].time)++j;
 int p=max(0,j-1),q=min(j+2,last);
 float width=poses[j+1].time-poses[j].time,t=ramp(poses[j].time,poses[j+1].time,f);
 V a=sample(poses[j]),b=sample(poses[j+1]);
 V d0=(b-sample(poses[p]))*(width/(poses[j+1].time-poses[p].time));
 V d1=(sample(poses[q])-a)*(width/(poses[q].time-poses[j].time));
 return mix(a,b,smooth(t))+(d0*(1-t)-d1*t)*(t*(1-t));}
inline State state(float f){
 V eye=interpolate(f,[](const State&k){return k.eye;});
 V look=interpolate(f,[](const State&k){return V{k.yaw,k.pitch,k.roll};});
 V other=interpolate(f,[](const State&k){return V{k.zoom,k.height,0};});
 return {f,eye,look.x,look.y,other.x,look.z,interpolate(f,[](const State&k){return k.turn;}),other.y};}
inline float weight(float f){return 1-s(2092,2106,f);}
inline void setCamera(float f,Camera&camera){
 if(!solveShot(f))return;float t=weight(f);
 auto v=state(f).view();
 camera.eye=mix(camera.eye,v.eye,t);camera.target=mix(camera.target,v.target,t);
 camera.roll=mix(camera.roll,v.roll,t);camera.fov=mix(camera.fov,v.fov,t);
 camera.shiftX*=1-t;camera.shiftY*=1-t;}
#endif
}

