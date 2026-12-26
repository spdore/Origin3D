#pragma once
#include "geometry.h"
#include "survey.h"
#include "atrium.h"
#include "survey_keys.h"
struct District{
 Batch& b;
 static V swatch(int i){
 constexpr V c[]={{.54f,.53f,.48f},{.72f,.67f,.65f},{.31f,.33f,.4f},{.21f,.23f,.26f},{.64f,.61f,.58f},{.57f,.45f,.385f},{.32f,.31f,.28f},{.64f,.635f,.64f}};
 return c[abs(i)%8];}
 static V signColor(int i){
 constexpr V c[]={{.012f,.081f,.25f},{.55f,.035f,.031f},{.028f,.021f,.056f},{.01f,.21f,.16f},{.49f,.21f,.008f},{.031f,.061f,.25f},{.37f,.015f,.066f}};
 return c[abs(i)%7];}
 void board(T base,V pos,float w,float h,int num){
 T a=base*tr(pos);b.cube(a,{0,0,-.12f},{w+.34f,h+.39f,.23f},Concrete,{.13f,.13f,.13f});
 b.cube(a,{},{w,h,.12f},Sign,signColor(num),.911f*num+.01f);}
 void tower(T base,float w,float h,float depth,int seed,int mat=Concrete,int quality=1){
 float x=.5f*w,z=.5f*depth;V c=swatch(seed);
 b.cube(base,{0,h*.5f,0},{w,h,depth},mat,c,noise(seed+12));
 if(!quality)return;
 b.cube(base,{0,h+.13f,0},{w+.14f,.36f,depth+.14f},Plain,c*.47f);
 b.cube(base,{w*.17f,h+1.36f,0},{w*.28f,2.45f,depth*.34f},Concrete,c*.81f);
 for(int j:{-1,1}){
 b.cube(base,{x*j,h+.48f,0},{.18f,.96f,depth},Plain,c*.5f);
 b.cube(base,{0,h+.48f,z*j},{w,.96f,.19f},Plain,c*.49f);
 b.cube(base,{x*j,h*.485f,z},{.29f,h*.97f,.36f},Plain,c*.44f);}
 if(quality<2)return;
 for(int j=0;j<6;j++){
 V p={-.23f*w+float(j%3)*1.67f,h+.694f,depth*.17f-float(j/3)*1.72f};
 b.cube(base,p,{1.47f,1.06f,1.57f},Plain,c*.62f);
 b.cube(base,p+Y*.545f,{1.21f,.07f,1.35f},Black);}
 V mast={.225f*w,h+1,-.07f*depth};
 b.rod(base,mast,mast+Y*6.7f,.056f,Metal);
 for(int j=0;j<5;j++)b.cube(base,mast+Y*(6-j*.62f),{2.2f,.068f,.06f},Metal);
 if(mat!=Glass){
 for(float y=3.2f;y<h-.2f;y+=3.2f){
 b.cube(base,{0,y,z},{w+.13f,.247f,.36f},Plain,c*.62f);
 b.cube(base,{x,y,0},{.31f,.25f,depth},Plain,c*.67f);
 b.cube(base,{-x,y,0},{.31f,.25f,depth},Plain,c*.67f);}
 }
 if(quality>=3){board(base,{0,h-4.f,z+.31f},.87f*w,3.78f,seed+3);
 board(base*tr({x-.05f,0,z+.36f})*rz(90),{.56f*h,0,0},h*.49f,1.97f,seed);
 for(float y=2;y<h-7;y+=6.4f)if(noise(seed*17+int(y))>.62f)board(base,{0,y,z+.25f},w*.69f,1.71f,seed+int(y));
 }}
 void glassHighrise(T base,float terrace=31.f){
 auto zone=[&](V p,float w,float h,float d){
 T a=base*tr(p);tower(a,w,h,d,1,Glass,1);
 for(int k:{-1,1}){
 b.cube(a,{k*.5f*w,h*.5f,.5f*d},{.55f,h,.55f},Metal);
 b.cube(a,{k*.499f*w,h*.5f,-.45f*d},{.62f,h,.56f},Metal);}
 for(float y=5.2f;y<h;y+=5.2f){
 b.cube(a,{0,y,.5f*d},{w,.096f,.18f},Metal);
 b.cube(a,{-.5f*w,y,0},{.21f,.096f,d},Metal);}
 };
 zone({},34,terrace,31);zone({5,terrace,-3},18,89-terrace,18);
 zone({-8,terrace,-4},8,85-terrace,15);zone({-3,terrace,-6},7,86-terrace,17);
 b.cube(base,{-6,(85.6f+terrace)*.5f,5.75f},{1.22f,85.6f-terrace,.68f},Plain,{.39f,.415f,.46f});
 b.cube(base,{0,terrace,0},{35,.97f,32},Metal);
 for(int j=-8;j<=8;j++)for(float side:{-1.f,1.f}){ b.cube(base,{2.f*j,terrace*.5f,side*15.54f},{.095f,terrace,.11f},Metal);b.cube(base,{side*17.07f,terrace*.5f,1.842f*j},{.114f,terrace,.094f},Metal);}
 }
 void skyline(V center,float radius,int count=46){
 for(int j=0;j<count;j++){
 float a=(j+.2f)*2*PI/count;
 float r=radius+noise(128+j)*.37f*radius;
 V p={r*cosf(a),0,r*sinf(a)};
 float h=18+noise(12763+j)*60;
 if(j%7==1)h*=1.68f;
 tower(tr(center+p-Y*80)*ry(270-a/rad),.174f*radius,h+80,.172f*radius,j*13,j%4==0?Glass:Concrete,0);
 }}
 void street(){
 {Batch::ActorScope road(b,Batch::Actor::street,"road");
 b.cube(T{},{0,-.17f,0},{590,.32f,590},Street,{.565f,.58f,.572f});}
 for(int j=-5;j<6;j++)for(int k:{-1,1}){
 b.cube(T{},{k*5.f,.005f,j*11.f},{.18f,.019f,5.5f},Stripe);
 b.cube(T{},{k*9.f,.005f,j*11.f},{.15f,.019f,5.5f},Stripe);}
 }
 void rubble(V center,float radius,int count,int seed,float size=1,bool (*clear)(V,float)=nullptr){
 for(int j=0;j<count;j++){
 int u=seed+j*7;
 float a=noise(u)*2*PI,d=sqrtf(noise(u+1))*radius;
 V p=center+V{d*cosf(a),0,d*sinf(a)};
 float r=(.12f+powf(noise(u+2),3.f)*1.67f)*size;
 if(clear)for(int k=1;k<=48&&!clear(p,r);k++){
  int candidate=u+12771*k;
  a=noise(candidate)*2*PI;d=sqrtf(noise(candidate+1))*radius;
  p=center+V{d*cosf(a),0,d*sinf(a)};
 }
 p.y+=r*.26f+(1-d/radius)*size*(noise(u+3)*.73f);
 b.put(j%6?b.shard:b.box,tr(p)*ry(noise(u+4)*180)*rz(noise(u+5)*42)*sc({r,r*(.24f+.57f*noise(u+6)),r*1.16f}),Rock,swatch(u));}
 }
 void reveal(float f){
 street();Atrium::Street{b}.build();
 {rubble({-7,0,5},7,1860,114,.194f);rubble({0,0,-8},17,630,1,.593f);rubble({-8.2f,0,9.93f},2.48f,531,815,.102f);}
 }
};
