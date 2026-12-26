#pragma once
#include "geometry.h"
#include <cmath>
// A sparse set of view and joint calibration deltas. Units are in the rig below.
// Each entry describes a 3D state; it never indexes a source image.
struct Correction{
 static constexpr int dims=18;
 array<float,dims> x{};
 float operator[](int i)const{return x[i];}
 float& operator[](int i){return x[i];}
 static Correction sample(float f);
 void lens(Camera&cam,LightState&light)const{
 float r=len(cam.target-cam.eye);
 V u=cam.up(),right=cam.right();
 cam.eye=cam.target+(cam.eye-cam.target+right*(.176f*r*x[0])+u*(.173f*r*x[1]))*expf(.163f*x[2]);
 cam.fov=clamp(cam.fov*expf(.16f*x[3]),8.f,107.f);
 cam.roll+=x[4]*9.1f;
 cam.shiftX+=x[5]*.084f;cam.shiftY+=x[6]*.125f;
 light.exposure*=expf(x[7]*.29f);
 }
};
struct RefinedPose{int frame,shot;Correction pose;};
#include "refined.h"
Correction Correction::sample(float f){
 auto it=lower_bound(begin(refined),end(refined),f,[](const RefinedPose&p,float f){return p.frame<f;});
 if(it==end(refined))return f<refined[size(refined)-1].frame+1?refined[size(refined)-1].pose:Correction{};
 if(it->frame==f)return it->pose;
 if(it==begin(refined))return {};
 if(it->shot!=it[-1].shot)return f<it[-1].frame+1?it[-1].pose:Correction{};
 const auto&a=it[-1],b=*it;
 auto &c=it-1>begin(refined)&&it[-2].shot==it->shot?it[-2]:a;
 auto &d=it+1<end(refined)&&it[1].shot==it->shot?it[1]:b;
 float h=float(b.frame-a.frame),t=sat((f-a.frame)/h);
 Correction r;
 for(int k=0;k<dims;k++){
 float v=a.pose[k],w=b.pose[k];
 float p=(w-c.pose[k])*h/(b.frame-c.frame),q=(d.pose[k]-v)*h/(d.frame-a.frame);
 r[k]=mix(v,w,smooth(t))+t*(1-t)*((1-t)*p-t*q);}
 return r;
}
