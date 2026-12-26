#pragma once
#include "lettering.h"
// Parametric strokes on a building. All coordinates are model-local.
inline void rooftopSign(Batch&b,Lettering&letters,T base){
 auto stroke=[&](T place,const char*seq,float w=1.11f){
 V p{};bool down=false;
 while(*seq){
 if(*seq=='/'){seq++;down=false;continue;}
 float x=(*seq++-'0')-4.5f;float y=4.5f-(*seq++-'0');
 V q={x,y,0};
 if(down&&len(q-p)>.001f){
 float h=len(q-p);
 b.cube(place*axis(p,q),{0,h*.5f,0},{w,h+w*.73f,.231f},Light,{.914f,.821f,.831f});}
 p=q;down=true;}};
 auto row=[&](T pose,float step,initializer_list<const char*> text){
 float x=-.5f*step*(text.size()-1);
 for(auto glyph:text){stroke(pose*tr({x,0,.11f})*scale(.086f*step),glyph);x+=step;}};
 V red={.641f,.06f,.162f};
 for(float x:{-3.46f,3.46f})b.cube(base,{x,1.46f,-.7f},{.259f,24,.274f},Metal);
 b.cube(base,{0,0,-.21f},{10.64f,10.51f,.34f},Light,{.463f,.461f,.497f});
 b.cube(base,{0,0,0},{9.79f,9.74f,.111f},SignPaint,red);
 row(base*tr({0,3.11f,0}),2.19f,{"11060827/3271/3383/61676848362646377898","11061827/3392/606748","4009/15446677497896","5245281704226183978558"});
 row(base*tr({0,.17f,0}),3.11f,{"40118183/0113/236365/43366485/06163979/363748/6489","1181881811"});
 row(base*tr({0,-2.95f,0}),1.76f,{"3152735628/4104/6082/8091","313713/61698895","1494","12827839/80719081"});
 T upper=base*tr({-2.84f,6.87f,-.32f});
 b.cube(upper,{},{5.126f,3.184f,.16f},SignPaint,red);letters.print(upper*tr(Z*.16f),"ECC",4.23f,1.25f,Light);
 T lower=base*tr({0,-9.719f,1.32f});
 b.cube(lower,{},{10.51f,4.31f,.14f},SignPaint,{.045f,.486f,.322f});
 row(lower,2.866f,{"11197794","802441/4449","3152735628/4104"});
 for(int i=0;i<5;i++)b.cube(base,{0,-13.2f-i*2.68f,0},{10.4f,2.4f,.12f},Sign,{.105f+.075f*i,.235f,.328f},.31f*i+.1f);
}
inline void craneLattice(Batch&b,T t){
 V red={.62f,.058f,.047f};
 for(int side:{-1,1})b.rod(t,{side*.78f,0,0},{side*.78f,39.8f,0},.118f,Plain,red);
 b.rod(t,{0,0,-1.31f},{0,39.8f,-1.31f},.124f,Plain,red);
 for(int i=0;i<25;i++){
 float d=i%2?.78f:-.78f,h=i*1.59f;
 b.rod(t,{d,h,0},{-d,h+1.59f,0},.066f,Plain,red);
 b.rod(t,{d,h,0},{0,h+1.59f,-1.31f},.064f,Plain,red);
 b.rod(t,{-d,h,0},{d,h,0},.052f,Plain,red);}
}
