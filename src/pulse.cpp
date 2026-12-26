#define WIN32_LEAN_AND_MEAN
#define FITTING_PULSE
#include <windows.h>
#include <d3d11.h>
#include "scene.h"
#include "gpu.h"
#include "format.h"
#include <thread>
// Paired renders isolate light transmitted through the creature's dorsal mantle.
// A pair differs only in emitted radiance. Red signs, the suit and cars do not
// contribute to the differential, even when they cross the fit window.
struct LightFit {
 Scene scene;
 Renderer g;
 int width,height;
 vector<U> image,base;
 ofstream log{"reports/pulse.csv"},keys{"work/pulse_keys.h"};
 vector<float> areaErrors,before,after;
 LightFit(int width):g(width,width*9/16,scene.b,768),width(width),height(width*9/16){
 ComPtr<IDXGIDevice> scheduler;
 if(SUCCEEDED(g.d.As(&scheduler)))scheduler->SetGPUThreadPriority(-4);
 log<<"frame,targetX,targetY,area_reference,initialX,initialY,area_before,projectedX,projectedY,area_after,shiftX,shiftY,light_gain\n";
 keys<<"#pragma once\nstatic constexpr PulseKey pulseKeys[]={\n"<<fixed<<setprecision(6);}
 static V data(int f){
 auto&m=observations[f];return {m.rx/10000,m.ry/10000,4*m.redCount/(W*H)};}
 V measure(int f,float intensity,V offset){
 Camera c=scene.cam;c.shiftX+=offset.x;c.shiftY+=offset.y;
 auto render=[&](float gain,vector<U>&out){
 auto&node=scene.b.items[scene.monster.dorsal].front();
 node.tint.w=gain;
 g.render(scene.b,c,scene.light,float(f));g.pixels(out);};
 render(0,base);render(intensity*offset.z,image);
 double X=0,Y=0,S=0;
 for(int y=0;y<height;y++)for(int x=0;x<width;x++){
 U k=y*width+x;
 int r=image[k]&255,green=(image[k]>>8)&255,b=(image[k]>>16)&255;
 if(r<=105||r-green<45||r-b<23||r<int(base[k]&255)+6)continue;
 float w=s(105,155,float(r))*s(45,95,float(r-green))*s(23,73,float(r-b));
 X+=w*(x+.5);Y+=w*(y+.5);S+=w;}
 return {float(X/max(S,.01)/width),float(Y/max(S,.01)/height),float(S/(width*height))};
 }
 void span(int first,int end){
 vector<V> fit(F),initial(F),target(F);
 for(int f=first;f<end;f++){
 auto&x=fit[f];x={0,0,1};
 V t=data(f);target[f]=t;
 scene.evaluate(float(f));float intensity=scene.b.items[scene.monster.dorsal].at(0).tint.w;
 for(int i=0;i<4;i++){
 V r=measure(f,intensity,x);
 if(!i)initial[f]=r;
 float area=(t.z+.000056f)/(r.z+.000056f);
 x.z=clamp(x.z*powf(area,.54f),.167f,2.832f);
 float trust=s(.000017f,.000378f,t.z)*s(.00002f,.000244f,r.z);
 float d=(r.x-t.x)*(r.x-t.x)*3.16f+(r.y-t.y)*(r.y-t.y);
 trust*=s(.244f,.078f,d);
 if(t.x<0||r.z<.00004f)trust=0;
 float maxX=f<2563?.083f:f<2776?.051f:.135f;
 float maxY=f<2563?.115f:f<2776?.063f:.128f;
 x.x=clamp(.892f*x.x+.813f*(t.x-r.x)*trust,-maxX,maxX);
 x.y=clamp(.908f*x.y+.813f*(t.y-r.y)*trust,-maxY,maxY);
 }
 if(!(f%40))cout<<"paired light samples "<<f<<endl;
 }
 float pre=0,post=0,m1=0,m2=0;int count=0;
 for(int f=first;f<end;f++){
 V x{};float sum=0;
 float sigma=f<2563?2.95f:f<2776?5.34f:2.11f;
 for(int j=max(first,f-11);j<min(end,f+12);j++){
 float w=bell((f-j)/sigma);sum+=w;x=x+fit[j]*w;}
 x=x/sum;
 float blend=(first==2563?1.f:s(float(first),first+5.f,float(f)))*(end==2563?1.f:s(end-1.f,end-6.f,float(f)));
 x=mix(V{0,0,1},x,blend);
 keys<<"{"<<f<<",{"<<x.x<<"f,"<<x.y<<"f,"<<x.z<<"f}},\n";
 scene.evaluate(float(f));V t=target[f],a=initial[f],z=measure(f,scene.b.items[scene.monster.dorsal].at(0).tint.w,x);
 auto write=[&](V p){log<<","<<p.x<<","<<p.y<<","<<p.z;};
 log<<f;write(t);write(a);write(z);write(x);log<<"\n";
 auto error=[&](V p){return hypotf((p.x-t.x)*1104,(p.y-t.y)*622);};
 if(t.z>.00017f&&a.z>.00003f&&z.z>.00003f){
 pre+=error(a);post+=error(z);count++;}
 m1+=abs(a.z-t.z);m2+=abs(z.z-t.z);
 }
 cout<<"interval "<<first<<".."<<end-1<<" centroid (n="<<count<<",reference pixels) "<<pre/max(count,1)<<" -> "<<post/max(count,1)<<", area error fraction "<<m1/(end-first)<<" -> "<<m2/(end-first)<<endl;
 }
 void run(){
 span(2437,2563);span(2563,2776);span(3396,3453);
 keys<<"};\n";keys.flush();log.flush();if(!keys||!log)throw runtime_error("pulse output");}
};
int main(int argc,char**argv)try{
 LightFit pass(argc>1?atoi(argv[1]):384);pass.run();
 return 0;
}catch(exception&e){cerr<<e.what()<<endl;return 1;}
