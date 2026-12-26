#pragma once
#include "geometry.h"
namespace Portrait {
struct Optics{
 float slope=.228f,camber=.023f,width=.612f,height=.314f,spread=.946f,lift=.427f,oval=.171f,wrap=0,depth=.179f;
};
struct Keyframe{float f;V shift,rotate;};
#include "face_keys.h"
#include "gaze_keys.h"
inline T adjust(T head,V shift,V rotate){
 V dimension={len(head.x),len(head.y),len(head.z)};
 T q{unit(head.x),unit(head.y),unit(head.z),head.o};
 return q*tr(shift)*ry(rotate.y)*rx(rotate.x)*rz(rotate.z)*sc(dimension);}
inline Keyframe sample(float f,const Keyframe*p,int n){
 int i=0;while(i<n-2&&p[i+1].f<f)i++;
 const auto &a=p[max(0,i-1)],&b=p[i],&c=p[i+1],&d=p[min(n-1,i+2)];
 float h=c.f-b.f,t=ramp(b.f,c.f,f);
 auto one=[&](V Keyframe::*m){
 auto u=(c.*m-a.*m)*(h/(c.f-a.f)),v=(d.*m-b.*m)*(h/(d.f-b.f));
 return mix(b.*m,c.*m,smooth(t))+t*(1-t)*((1-t)*u-t*v);};
 return {f,one(&Keyframe::shift),one(&Keyframe::rotate)};}
inline T place(T head,float frame){
#ifdef CALIBRATE_FACE
 return head;
#else
 if(frame<=2099||frame>=2210)return head;
 Keyframe a=sample(frame,keys,int(size(keys)));float w=s(2099,2119,frame);
 auto fitted=adjust(head,a.shift*w,a.rotate*w);
#ifdef CALIBRATE_GAZE
 return fitted;
#else
 auto late=sample(frame,residual,int(size(residual)));float gain=s(2106,2116,frame);
 return adjust(fitted,late.shift*gain,{});
#endif
#endif
}
}
