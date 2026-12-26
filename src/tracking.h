#pragma once
#include "geometry.h"
#include "measured.h"
struct Marks{
 V eye={-1,-1,0},gem={-1,-1,0},glow={-1,-1,0};
 static V sample(float f,int id,int first,int last,float sigma=1.34f){
 int m=int(f);V p{};float w=0;
 for(int i=max(m-5,first);i<=min(m+5,last);i++){
 const auto&r=observations[i];
 V q=id==0?V{r.ex,r.ey,0}:id==1?V{r.cx,r.cy,0}:V{r.gx,r.gy,0};
 if(q.x<0||q.y<0)continue;
 float k=bell((i-f)/sigma);p=p+q*k;w+=k;}
 if(w<.014f)return {-1,-1,0};
 return p/(10000*w);}
 Marks(float f){
 if(f>=2075&&f<2210){
 if(f>=2116)eye=sample(f,0,2116,2209);
 gem=sample(f,1,2080,2209);
 if(gem.x<0&&f>=2140&&f<2163)gem=mix(sample(2140,1,2138,2141),sample(2162,1,2161,2165),ramp(2140,2162,f));
 }else if(f>=2880&&f<3081){
 eye=sample(f,0,2880,3080,.93f);glow=sample(f,2,2880,3080,.93f);
 }}
 void fit(Camera&cam,V a,V c,float f)const{
 if(eye.x<0&&gem.x<0)return;
 V u=cam.project(a),v=cam.project(c);
 float alpha=s(2081,2091,f);
 if(eye.x>0&&gem.x>0&&f>=2116){
 V r=eye-gem;V t=u-v;t.z=0;
 r.x*=16.f/9;t.x*=16.f/9;
 float z=clamp(len(r)/max(.01f,len(t)),.7f,1.42f);
 float angle=atan2f(r.y,r.x)-atan2f(t.y,t.x);angle=atan2f(sinf(angle),cosf(angle));
 float weight=s(2116,2128,f);
 cam.roll+=weight*clamp(angle/rad,-12.f,12.f);
 cam.fov=mix(cam.fov,2*atanf(tanf(cam.fov*rad/2)/z)/rad,weight);
 u=cam.project(a);v=cam.project(c);
 }
 V adjust=gem.x>0?(gem-v):(eye-u);
 if(gem.x>0&&eye.x>0)adjust=mix(adjust,eye-u,.5f*s(2117,2129,f));
 cam.shiftX+=alpha*clamp(adjust.x,-.23f,.23f);
 cam.shiftY+=alpha*clamp(adjust.y,-.32f,.32f);
 }
};
