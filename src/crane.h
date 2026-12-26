#pragma once
#include "survey.h"
#include "survey_keys.h"
#include "tracking.h"
namespace Survey {
template<class F>inline V interpolate(float f,F fetch){
 constexpr int count=int(size(keys));int n=0;
 while(n<count-2&&f>keys[n+1].time)n++;
 int m=max(0,n-1),k=min(n+2,count-1);
 float h=keys[n+1].time-keys[n].time;
 float t=ramp(keys[n].time,keys[n+1].time,f);
 V a=fetch(n),b=fetch(n+1);
 V left=(b-fetch(m))*(h/(keys[n+1].time-keys[m].time));
 V right=(fetch(k)-a)*(h/(keys[k].time-keys[n].time));
 return mix(a,b,smooth(t))+(left*(1-t)-right*t)*(t*(1-t));
}
inline float blend(float f){return s(2071,2106,f);}
inline void pose(float frame,V&angle,V&head,V&offset){
 float t=blend(frame);
 angle=mix(angle,interpolate(frame,[](int i){return keys[i].chest;}),t);
 head=mix(head,interpolate(frame,[](int i){return keys[i].look;}),t);
 offset=mix(offset,mount,t);
}
inline void rig(float frame,V gem,Camera&cam){
 V c=interpolate(frame,[](int i){return keys[i].eye;});
 V g=interpolate(frame,[](int i){return V{keys[i].focal,keys[i].roll};});
 V pixel=interpolate(frame,[](int i){return gems[i].v;});
 V measured=Marks(frame).gem;
 if(measured.x>0){
 V hit={measured.x*960,measured.y*540};
 pixel=frame<2106?hit:pixel+(hit-pixel)*(.959f*s(34,8,len(hit-pixel)));
 }
 Camera q=principal(c,gem,pixel,g.x,g.y);float t=blend(frame);
 V look=unit(mix(cam.forward(),q.forward(),t));
 cam.eye=mix(cam.eye,q.eye,t);
 cam.target=cam.eye+look*mix(len(cam.target-cam.eye),25.f,t);
 cam.roll=mix(cam.roll,q.roll,t);cam.fov=mix(cam.fov,q.fov,t);
 cam.shiftX*=1-t;cam.shiftY*=1-t;
}
}
