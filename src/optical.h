#pragma once
#include "scene.h"
#include "format.h"
namespace optical {
using namespace Portrait;
struct Ellipse {
 V c{};float major=0,minor=0,angle=0,area=0;
};
struct Moments {
 double n=0,x=0,y=0,xx=0,xy=0,yy=0;
 int bottom=0,top=H;
 void include(float u,float v,double weight){
 n+=weight;x+=weight*u;y+=weight*v;xx+=weight*u*u;yy+=weight*v*v;xy+=weight*u*v;
 top=min(top,int(v));bottom=max(bottom,int(v));}
 void edge(V a,V b){
 double k=double(a.x)*b.y-double(a.y)*b.x;
 n+=k;x+=k*(a.x+b.x)/3;y+=k*(a.y+b.y)/3;
 xx+=k*(sq(a.x)+a.x*b.x+sq(b.x))/6;
 yy+=k*(sq(a.y)+a.y*b.y+sq(b.y))/6;
 xy+=k*((a.x+b.x)*(a.y+b.y)+a.x*a.y+b.x*b.y)/12;}
 static double sq(double x){return x*x;}
 Ellipse result()const{
 if(abs(n)<1.e-5)return {};
 double u=x/n,v=y/n,g=xx/n-u*u,h=yy/n-v*v,q=xy/n-u*v;
 double r=hypot(g-h,2*q);
 return {{float(u),float(v)},float(2*sqrt(max(.00001,(g+h+r)*.5))),float(2*sqrt(max(.00001,(g+h-r)*.5))),float(.5*atan2(2*q,g-h)/rad),float(abs(n))};}
};
struct View{
 V r,t,f,eye,mid;
 explicit View(const Camera&cam){
 float size=270/tanf(.5f*rad*cam.fov);
 r=cam.right()*size;t=-size*cam.up();f=cam.forward();eye=cam.eye;mid={960*(.5f+cam.shiftX),540*(.5f+cam.shiftY)};}
 V project(V p)const{
 V d=p-eye;float q=1/max(.1f,dot(f,d));
 return mid+V{dot(d,r)*q,dot(d,t)*q};}
};
struct Pair{
 int frame;T base;View camera;
 Ellipse eye[2];
 V ear,chin,crest;
};
using Ring=array<V,40>;
Ring templateLens(const Optics&v){
 Ring points{};
 for(int i=0;i<int(points.size());i++)points[i]=shell::lens(float(i)/points.size(),.942f,false,v);
 return points;}
Ellipse project(const Pair&pair,T head,const Ring&ring,int k){
 T m=head*sc({k?1.f:-1.f,1,1});
 auto first=pair.camera.project(m(ring.back())),a=V{};
 Moments e;
 for(auto p:ring){V b=pair.camera.project(m(p))-first;e.edge(a,b);a=b;}
 auto z=e.result();z.c=z.c+first;z.area*=.5f;return z;}
float diff(float a,float b){return remainderf(a-b,180.f);}
void collect(Pair&pair,const Byte*buf){
 auto ring=templateLens(Optics{});
 V a=project(pair,pair.base,ring,0).c,b=project(pair,pair.base,ring,1).c;
 Moments m[2];
 vector<float> weights(W*176);
 vector<int> queue;
 for(int j=0;j<176;j++)for(int i=334;i<629;i++){
 int l=buf[j*W+i];if(l<151)continue;
 int g=N+j/2*W+(i&~1);
 int u=buf[g],v=buf[g+1];if(u>=124||v<121)continue;
 V p={(i+.5f)*960.f/W,(j+.5f)*540.f/H};
 if(min(len(p-a),len(p-b))>41)continue;
 float w=s(151,202,float(l))*s(124,109,float(u));
 if(w>.021f)weights[j*W+i]=w;}
 for(int i=0;i<W*176;i++)if(weights[i]>0){
 queue.clear();queue.push_back(i);Moments part;
 while(queue.size()){
 int j=queue.back();queue.pop_back();if(weights[j]==0)continue;
 part.include((j%W+.5f)*960.f/W,(j/W+.5f)*540.f/H,weights[j]);weights[j]=0;
 for(int k:{j-1,j+1,j-W,j+W})if(k>=0&&k<W*176&&weights[k]>0)queue.push_back(k);}
 auto p=part.result();int k=len(p.c-a)>len(p.c-b);
 if(part.n>m[k].n&&len(p.c-(k?b:a))<25)m[k]=part;
 }
 for(int k=0;k<2;k++)if(m[k].n>46&&m[k].top>1)pair.eye[k]=m[k].result();
}
}

