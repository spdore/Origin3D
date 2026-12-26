#pragma once
#include "geometry.h"
namespace torsoForm {
// One continuous surface from the ankle to the heel and forefoot.
// The transverse arch, tendon ridges and five pads belong to this mesh.
struct Sole{
 static constexpr int ring=96;
 int shape[2],base[2];
 static V point(float u,float v,float side){
 float angle=(u-.5f)*2*PI;
 // More samples across the toes than on the rear of the calcaneus.
 angle-=.363f*sinf(angle)*s(.037f,.571f,v);
 float x=-sinf(angle),z=cosf(angle);
 auto root=[](float t,float p){return copysignf(powf(abs(t),p),t);};
 V curve=path(v,{{0,{1.063f,1.012f,1.074f}},{.102f,{.781f,1.149f,1.234f}},
 {.216f,{.52f,1.173f,1.642f}},{.333f,{.277f,1.221f,2.411f}},
 {.433f,{.069f,1.383f,3.305f}},{.538f,{-.158f,1.474f,4.025f}},
 {.661f,{-.428f,1.531f,4.67f}},{.732f,{-.655f,1.528f,4.746f}},
 {.808f,{-.884f,1.351f,4.46f}},{.865f,{-.98f,1.246f,4.259f}},
 {.908f,{-1.f,1.073f,4.033f}},{.96f,{-1,.731f,3.316f}},{1,{-1,0,1.39f}}});
 float heel=path(v,{{0,{-1.019f}},{.24f,{-1.242f}},{.569f,{-1.311f}},{.861f,{-1.127f}},{.935f,{-.931f}},{1,{1.39f}}}).x;
 float p=1-s(.198f,.63f,v)*.343f;
 float dx=root(x,mix(1,.911f,s(.227f,.647f,v)));
 float dz=root(z,p);
 float a=.5f*(curve.z+heel)+dz*.5f*(curve.z-heel);
 float inner=s(-.077f,1,-side*x);
 float arch=bell((a-1.36f)/1.046f)*inner;
 float w=curve.y*(1-.22f*arch+.089f*bell((a-3.22f)/.633f)-.125f*bell((a+.51f)/.65f));
 float b=dx*w+.142f*side*bell((a-3.17f)/1.37f);
 float y=curve.x+.251f*arch*s(.32f,.85f,v);
 float q=-side*b;
 float ridges=0,groove=0,pad=0;
 constexpr float centers[]={.814f,.236f,-.247f,-.729f,-1.152f};
 constexpr float radii[]={.335f,.245f,.238f,.222f,.211f};
 for(int t=0;t<5;t++){
 float d=(q-centers[t])/radii[t];
 float pos=a+.116f*t;
 ridges+=bell(1.182f*d)*bell((pos-3.78f)/.52f)*(.241f-.015f*t);
 pad=max(pad,bell(.872f*d));
 if(t>0)groove=max(groove,bell((q-(centers[t]+radii[t]))/.068f));}
 float front=s(.281f,.631f,v)*(1-s(.828f,.971f,v))*s(.33f,.83f,z);
 float cut=groove*s(3.131f,4.f,a);
 float crown=ridges-.082f*cut;
 y+=front*crown;
 a+=front*front*(.258f*pad-.16f*cut-.202f*max(-q,0.f));
 y+=.063f*bell((a-2.02f)/1.02f)*s(.0f,.48f,z)*cosf(9*q-.38f*a)*s(.611f,.307f,v);
 b+=x*.157f*bell((v-.176f-.022f*x)/.059f)*bell(z/.477f);
 a+=.157f*bell((q-.143f)/.245f)*bell((v-.234f)/.157f)*s(.47f,.94f,z);
 b+=x*.039f*bell((v-.112f+.019f*z)/.021f);
 if(v>=1)return {0,-1,1.39f};
 return {b,max(-1.f,y),a};}
 void make(Batch&b){
 for(int i=0;i<2;i++){
 base[i]=int(b.vertices.size());
 int m=shape[i]=b.start(i?"right | heel, arch, tendons and pads":"left | heel, arch, tendons and pads");
 b.grid(ring,68,[&](float u,float v){return point(u,v,i?1.f:-1.f);},true);b.end();}}
 void attach(Batch&b,int i,Batch::Section leg,T root,V foot,V axis){
 if(leg.n!=ring)throw runtime_error("ankle topology");
 float side=i?1.f:-1.f;

 // Pitch follows a lifted ankle. The planted sole remains on the street.
 float airborne=s(1.22f,6.3f,root(foot).y);
 T o=tr(foot)*ry(side*28.9f)*rx(airborne*clamp(23.f+axis.z*28.f,-14.f,55.f));
 int stride=ring+1,first=leg.m-11;
 Vertex*v=b.vertices.data()+leg.base;
 auto*st=b.vertices.data()+base[i];
 if(airborne>0){
 auto position=[&](int a){return v[first*stride+a].p;};
 V x=unit(position(ring/4)-position(3*ring/4)),z=unit(position(ring/2)-position(0));
 V y=unit(cross(z,x));T limb{x,y,cross(x,y),foot};
 T lift=limb*ry(8.11f*side)*rx(24.1f);
 float amount=airborne*(.69f+.31f*s(-.93f,-.51f,axis.y));
 V goal=unit(mix(o.z,lift.z,amount)),a=unit(mix(o.x,lift.x,amount));
 V ortho=unit(cross(goal,a));o={a,ortho,cross(a,ortho),foot};
 }
 for(int j=0;j<=ring;j++){
 auto&from=v[first*stride+j];
 auto&to=st[j];
 V end=o(to.p),m=unit(end-from.p);float d=len(end-from.p);
 V in=unit(from.p-v[(first-1)*stride+j].p);
 V out=unit(o.rot(st[stride+j].p-to.p));
 float proj=dot(m,in),turn=dot(m,out);
 V a=from.p+min(.981f,.47f*d)*unit(mix(m,in,s(-.44f,.321f,proj)));
 V c=end-min(.846f,.37f*d)*unit(mix(m,out,s(-.33f,.36f,turn)));
 for(int k=first+1;k<=leg.m;k++){
 float t=float(k-first)/(leg.m-first),u=1-t;
 auto&pt=v[k*stride+j];
 V p=from.p*(u*u*u)+3*u*t*(a*u+c*t)+end*(t*t*t);
 pt.p=p;
 if(k==leg.m)pt.n=unit(o.rot(to.n));}}
 for(int i=first;i<leg.m;i++)for(int j=0;j<=ring;j++){
 int at=i*stride+j;
 V a=v[at+(j==ring?1-ring:1)].p-v[at+(j==0?ring-1:-1)].p;
 V height=v[at+stride].p-v[at-stride].p;
 V normal=unit(cross(a,height));
 if(dot(normal,normal)>.92f)v[at].n=normal;}
 b.put(shape[i],root*o,Silver,{.847f,.824f,.8f},5+float(i));}
};}
