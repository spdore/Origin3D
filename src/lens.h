#pragma once
#include "geometry.h"
#include "tracking.h"
// Small, damped resection problem. Camera translation, roll, field of view and principal point.
// The input tracks are landmark coordinates; no samples of any image are used by this solver.
struct LensSolver{
 struct Control {V world,target;float weight;};
 using P=array<float,7>;
 using Error=array<float,20>;
 static Camera decode(const Camera&base,const P&x){
 Camera c=base;
 c.eye=c.eye+V{x[0]*6,x[1]*6,x[2]*7};
 c.eye.z=max(7.35f,c.eye.z);
 c.roll+=x[3]*17;c.fov=clamp(c.fov*expf(x[4]*.4f),22.f,62.f);
 c.shiftX+=x[5]*.29f;c.shiftY+=x[6]*.29f;
 return c;
 }
 static Camera solve(const Camera&base,initializer_list<Control> controls,float influence){
 auto residual=[&](const P&x){
 Camera c=decode(base,x);Error r{};
 int k=0;
 for(auto&a:controls){
 V uv=c.project(a.world);
 r[k++]=clamp(uv.x-a.target.x,-2.f,2.f)*a.weight*1.77778f;
 r[k++]=clamp(uv.y-a.target.y,-2.f,2.f)*a.weight;}
 float penalty[]={.051f,.043f,.061f,.072f,.04f,.035f,.035f};
 for(int i=0;i<7;i++)r[k++]=x[i]*penalty[i];
 return r;};
 return decode(base,minimise(residual,influence));}
 template<class Fn>static P minimise(Fn residual,float influence){
 P x{};
 for(int pass=0;pass<6;pass++){
 Error err=residual(x),grad[7];
 for(int i=0;i<7;i++){
 P test=x;test[i]+=.002f;grad[i]=residual(test);
 for(int k=0;k<20;k++)grad[i][k]=(grad[i][k]-err[k])*500;}
 float normal[7][8]={};
 for(int i=0;i<7;i++){
 for(int j=0;j<7;j++)normal[i][j]=inner_product(begin(grad[i]),end(grad[i]),begin(grad[j]),0.f);
 normal[i][i]+=.0006f;
 normal[i][7]=-inner_product(begin(grad[i]),end(grad[i]),begin(err),0.f);}
 for(int i=0;i<7;i++){
 float d=normal[i][i];
 for(int k=i;k<=7;k++)normal[i][k]/=d;
 for(int j=0;j<7;j++)if(i!=j){
 float a=normal[j][i];
 for(int k=i;k<8;k++)normal[j][k]-=a*normal[i][k];}}
 for(int i=0;i<7;i++)x[i]=clamp(x[i]+.82f*clamp(normal[i][7],-.57f,.57f),-1.33f,1.33f);}
 for(float&v:x)v*=influence;
 return x;}
 static V eyeTarget(float f,const Marks&marks){
 V e=path(f,{{2879,{.286f,.395f}},{2890,{-.067f,.66f}},{2906,{.04f,.576f}},{2925,{.249f,.43f}},{2946,{.191f,.641f}},{2964,{.219f,.553f}},{2983,{.121f,.75f}},{3001,{.066f,.56f}},{3025,{.139f,.64f}},{3045,{.054f,.67f}},{3063,{.133f,.611f}},{3085,{.199f,.392f}}});
 if(marks.eye.x>=0)e=mix(e,marks.eye,.79f*s(2905,2912,f)*s(3081,3075,f)*s(.28f,.2f,len(marks.eye-e)));
 return e;}
 static void horn(Camera&cam,float f,V eye,V hold,V snout,V tip,const Marks&marks){
 V e=eyeTarget(f,marks);
 V h=path(f,{{2879,{.5f,.18f}},{2892,{.204f,.13f}},{2908,{.24f,.128f}},{2923,{.414f,.065f}},{2938,{.343f,.094f}},{2951,{.41f,.118f}},{2967,{.5f,.031f}},{2978,{.342f,.268f}},{2988,{.581f,-.166f}},{3007,{.663f,-.063f}},{3027,{.51f,-.135f}},{3045,{.242f,-.183f}},{3057,{.39f,.087f}},{3073,{.549f,.167f}},{3086,{.791f,.191f}}});
 if(marks.glow.x>0)h=mix(h,marks.glow,.32f*s(2937,2944,f)*s(3081,3075,f)*s(.27f,.17f,len(marks.glow-h)));
 V jaw=path(f,{{2879,{1.23f,.46f}},{2896,{.4f,.58f}},{2909,{.525f,.433f}},{2923,{.794f,.409f}},{2939,{.69f,.46f}},{2955,{.834f,.481f}},{2972,{1.19f,.42f}},{2980,{1.41f,.34f}}});
 float visible=s(2969,2956,f);
 cam=solve(cam,{{eye,e,1.f},{hold,h,.85f},{snout,jaw,.64f*visible},{tip,{h.x-.206f,-.092f,0},.26f*visible}},s(2880,2904,f));}
};
