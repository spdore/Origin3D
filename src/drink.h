#pragma once
#include "geometry.h"
#include "lettering.h"

// Procedural vector print. Coordinates follow millimetres on a developed
// cylinder. The alpha mask is generated from curves during initialization.
struct BeverageArt {
 static constexpr int width=1536,height=960;
 vector<uint8_t> data=vector<uint8_t>(width*height);
 float offset=0;
 void dab(float u,float v,float r){
 float k=height/128.f;
 float x=width*.5f+k*(offset+(u-35)*.846f-14.186f);
 float y=k*(70.21f+(u-35)*.526f+v);
 float radius=k*r;
 for(int j=max(0,int(y-radius-1));j<=min(height-1,int(y+radius+1));j++){
 for(int i=int(x-radius-1);i<=int(x+radius+1);i++){
 float dx=x-i,dy=y-j;
 int at=j*width+(i+2*width)%width;
 data[at]=max(data[at],uint8_t(255*sat(radius+.5f-sqrtf(dx*dx+dy*dy))));}}
 }
 void sweep(initializer_list<V> nodes){
 auto a=nodes.begin();int count=int(nodes.size());
 for(int j=0;j<count-1;j++){
 V p=a[j],q=a[j+1],c=a[max(0,j-1)],d=a[min(count-1,j+2)];
 V m=(q-c)*.46f,n=(d-p)*.46f;
 int steps=12+int(len(q-p)*12);
 for(int i=0;i<steps;i++){
 float t=float(i)/steps;V v=mix(p,q,smooth(t))+(m*(1-t)-n*t)*(t*(1-t));
 dab(v.x,v.y,max(.018f,v.z));}}
 }
 void pen(float x,float y,float scale,const char*s,float radius){
 bool old=false;V p;
 while(*s){if(*s=='/'){old=false;s++;continue;}
 V q={x+(*s++-'0')*scale,y+('9'-*s++)*scale,radius};
 if(old)sweep({p,q});old=true;p=q;}
 }
 void logo(){
 sweep({{14,19,.39f},{15,23,1.7f},{11,25,2.43f},{5,22,2.671f},{5,18,2.7f},{12,12,2.744f},{14,6,2.62f},{10,2,2.37f},{4,.1f,1.87f},{.1f,3,.98f},{1,8,.15f}});
 sweep({{24,29,2.841f},{21,14,2.86f},{19,4,2.531f},{20,.8f,1.99f},{24,1.8f,1.21f},{27,5,.28f}});
 sweep({{38,12,.68f},{36,17,1.68f},{31,16,2.25f},{27,10,2.699f},{26,4,2.752f},{28,1,2.45f},{32,2,1.71f},{36,8,.59f}});
 sweep({{38,16,2.474f},{36,5,2.712f},{37,1,2.1f},{40,1.5f,1.18f},{43,4,.35f}});
 sweep({{51,12,.41f},{51,16,1.601f},{48,17,2.324f},{44,15,2.534f},{44,12,2.32f},{49,7,2.442f},{49,3,2.27f},{46,.5f,1.91f},{42,1.4f,1.48f},{42,5,.181f}});
 sweep({{59,28,2.819f},{56,12,2.674f},{54,1,2.7f}});
 sweep({{56,8,1.8f},{60,15,2.01f},{64,16,2.47f},{65,13,2.77f},{64,3,2.843f},{66,1,2.07f},{70,4,.543f}});
 const char* kana[]={"1272451739/4569","1181/14854729","1464/4728/7080","1142/0445/795808","257569/0888"};
 for(int i=0;i<5;i++)pen(25+i*5.536f,20,.416f,kana[i],.427f);
 for(int i=0;i<=750;i++){
 float u=i/750.f;
 float y=-3.23f-3.51f*sinf(4.16f*u)-1.67f*sinf(7*u);
 dab(2+78*u,y,.057f+powf(sinf(PI*u),1.14f)*(.926f+2.749f*u));}
 float x=15;
 for(char c:string("ENERGY DRINK")){pen(x,-15.51f,.377f,Lettering::glyph(c),.567f);x+=Lettering::advance(c)*.42f;}
 }
 BeverageArt(){
 logo();offset=102.4f;logo();offset=0;
 for(int j=-5;j<5;j++)for(int i=0;i<4;i++){
 int x=width/2+j*28,y=56+i*6;
 for(int q=0;q<22;q++)if(noise(61*q+i+5*j)>.33f)data[x+q+y*width]=193;}
 }
};
struct PullTab {
 int disk,opener;
 PullTab(Batch&b){
 // Trace from the drinking aperture to the circular outer bead.
 disk=b.start("recessed can lid with aperture");
 b.grid(96,9,[](float u,float v){
 float t=u*2*PI;V d={cosf(t),0,-sinf(t)};
 V a={.0001f,0,-.01054f};
 float m=dot(d,a);
 float r=sqrtf(m*m+.02743f*.02743f-dot(a,a))-m;
 V q=a+mul({.00867f,0,.008366f},d);
 V p=mix(q,a+r*d,v);
 p.y=.124715f+.00062f*bell((v-.202f)/.123f)+.00023f*bell((v-.937f)/.031f)-.000395f*s( .08f,.014f,v);
 return p;},true);b.end();
 opener=b.start("pressed aluminum tab");
 b.grid(68,9,[](float u,float v){
 float t=u*2*PI;V d={cosf(t),0,-sinf(t)};
 auto soft=[](float q){return copysignf(powf(abs(q),.633f),q);};
 float x=soft(d.x),z=soft(d.z);
 V p=mix(V{.00593f*x,0,.00773f+.00391f*z},V{.00817f*x,0,.00356f+.01047f*z},v);
 p.y=.12751f+.00053f*bell((v-.835f)/.229f)+.00062f*bell((v-.122f)/.221f)+.048f*p.z;
 return p;},true);b.end();
 }
 void draw(Batch&b,T t){
 V silver={1.165f,1.29f,1.32f};
 b.put(b.torus,t*tr(Y*.12739f)*rx(90)*sc({.02794f,.02794f,.00941f}),Alum,{.631f,.706f,.699f});
 b.put(b.torus,t*tr(Y*.0024f)*rx(90)*sc({.02711f,.02711f,.019f}),Metal);
 b.put(b.cylinder,t*tr(Y*.00232f)*sc({.0278f,.000928f,.0278f}),Alum,{.472f,.537f,.598f});
 b.put(b.torus,t*tr(Y*.002636f)*rx(90)*sc({.02397f,.02397f,.014f}),Alum,{.462f,.579f,.581f});
 b.put(b.cylinder,t*tr(Y*.1221f)*sc({.02861f,.00141f,.02861f}),Black);
 b.put(b.torus,t*tr(Y*.12609f)*rx(90)*sc({.02673f,.02673f,.024f}),Alum,{.472f,.568f,.577f});
 b.put(disk,t,Alum,silver);
 b.oval(t,{0,.12213f,-.011f},{.0128f,.0012f,.0126f},Black);
 b.oval(t,{0,.12443f,-.00662f},{.00611f,.0004f,.0051f},Alum,silver);
 b.put(opener,t,Alum,silver);
 b.oval(t,{0,.128143f,-.000563f},{.00188f,.00068f,.00191f},Alum,silver);
 b.put(b.torus,t*tr({0,.12533f,.0146f})*rx(90)*sc({.008622f,.00671f,.00288f}),Alum,{.69f,.73f,.745f});
 for(int s:{-1,1}){
 T serial=t*tr({.01753f*s,.125176f,0})*ry(90*s);
 for(int i=0;i<5;i++){
 T code=serial*tr({(i-2)*.0038f,0,0});
 for(int j=0;j<3;j++){
 b.cube(code,{0,.000155f,(j-1.f)*.001127f},{.00273f,.000326f,.000297f},Alum,{.904f,.904f,.915f});
 b.cube(code,{(noise(i*31+j)-.5f)*.001732f,.000156f,0},{.000276f,.000323f,.0027f},Alum,{.94f,.964f,.981f});}}}
 }
};
