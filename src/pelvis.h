#pragma once
#include "thorax.h"
#include "junction.h"
namespace torsoForm {
// One waist loop splits along a shared 32-edge perineal seam. The outer
// half of each branch uses exactly 64 edges of the parent ring. The
// index buffers stay fixed through hip flexion and axial rotation.
struct Pelvis{
 static constexpr int n=sides,bands=24,legs=96,crutch=32,join=17;
 Batch::Section belt{};Junction patch;
 void bind(Batch::Section*thigh){
 patch.strip(belt,0,13,[](int,int){return -1;});
 for(int k=0;k<2;k++){
 patch.strip(thigh[k],0,14,[&](int i,int j){
 if(i)return -1;
 int sign=k?1:-1,a=(sign*(j-(k?24:72))+legs+48)%legs-48;
 if(abs(a)<=32)return belt.base+(n/2+sign*(32-a))%n;
 int other=(72-a+legs)%legs;
 return thigh[0].base+other;});}
 patch.prepare();}
 array<Vertex,n+1> lower{};
 array<V,crutch+1> medial{};
 void create(Batch&b){
 belt=b.flexible("waist | iliac crests and inguinal folds",n,bands);
 for(int j=0;j<=n;j++){
 float q=(float(j)/n-.5f)*2*PI;
 float a=sinf(q),c=cosf(q);
 float y=-.34f+(2.072f+.126f*c)*powf(abs(a),1.395f);
 float x=a*(3.679f+.082f*c);
 float z=(2.196f+.178f*abs(a))*c-.063f*bell(a/.19f)+.106f*c;
 z-=.273f*s(-.18f,-.83f,c)*bell((abs(a)-.422f)/.326f);
 lower[j]={{x,y,z},unit({a,.023f,c}),float(j)/n,y/14.7f};
 }
 lower[0]=lower[n];lower[0].u=0;
 for(int j=0;j<=crutch;j++){
 float t=float(j)/crutch;
 medial[j]={0,-.34f-1.994f*sinf(t*PI),2.302f*cosf(t*PI)-.063f};
 }
 medial[0]=lower[n/2].p;
 medial[crutch]=lower[n].p;
 }
 void pose(Batch&b,T root,T top,const Neck&torso){
 Vertex*v=b.vertices.data()+belt.base;
 constexpr int stride=n+1;
 for(int j=0;j<=n;j++){
 auto&k=torso.waist[j];
 V A=lower[j].p;
 V D=root.unrot(top.rot(k.p));
 V norm=root.unrot(top.rot(k.n));
 float x=abs(lower[j].n.x),z=lower[j].n.z,front=max(0.f,z);
 V B=A+lower[j].n*(.128f+.089f*(1-x))+Y*(.85f+1.06f*(1-x));
 V C=D-Y*.962f+norm*.149f;
 float w=s(2.456f,.796f,D.y-A.y);
 A.y=mix(A.y,min(A.y,D.y-1.102f),w);
 B=mix(B,mix(A,D,.274f)+lower[j].n*.087f,w);
 C=mix(C,mix(A,D,.715f)+norm*.076f,w);
 for(int i=0;i<=bands;i++){
 float t=float(i)/bands,r=1-t;
 auto&u=v[i*stride+j];
 u.p=A*(r*r*r)+3*t*r*(B*r+C*t)+D*(t*t*t);
 float cut=.053f*max(0.f,front)*(.7f+.3f*x);
 u.p=u.p+lower[j].n*(cut*16*t*t*r*r);
 u.v=mix(lower[j].p.y/14.7f,k.v,t);
 if(i==bands){u.n=norm;u.p=D;}
 }}
 for(int i=0;i<bands;i++)for(int j=0;j<=n;j++){
 int at=i*stride+j;
 V u=v[at+(j==n?1-n:1)].p-v[at+(j==0?n-1:-1)].p;
 V d=v[at+stride].p-v[i?at-stride:at].p;
 V a=unit(cross(u,d));
 v[at].n=dot(a,a)>.6f?a:lower[j].n;}
 b.put(belt.shape,root,Body);
 }
 static V reference(V axis){V v=cross(-Y,axis);return unit(Z+cross(v,Z)+cross(v,cross(v,Z))/max(.05f,1-axis.y));}
 void attach(Batch&b,Batch::Section leg,int k,float foldDepth){
 if(leg.n!=legs)throw runtime_error("leg correspondence");
 Vertex*v=b.vertices.data()+leg.base;
 Vertex*base=b.vertices.data()+belt.base;
 constexpr int width=legs+1;
 for(int j=0;j<=legs;j++){
 int sign=k?1:-1;
 int a=(sign*(j-(k?24:72))+legs+48)%legs-48;
 bool outer=abs(a)<=32;
 int ij=outer?n/2+sign*(32-a):a>0?a-32:a+64;
 V anchor=outer?base[ij].p:medial[ij];
 V normal=outer?base[ij].n:unit(V{0,-sinf(PI*ij/crutch),cosf(PI*ij/crutch)});
 V end=v[width*join+j].p;
 V axis=unit(v[width*(join+1)+j].p-end);
 V radial=v[width*join+j].n;
 V diff=end-anchor;
 float d=len(diff);
 V tangent=outer?unit(mix(unit(diff),unit(anchor-base[ij+n+1].p),.315f)):V{float(sign),0,0};
 if(outer)tangent=unit(mix(tangent,V{float(sign),0,0},s(28.f,34.f,float(abs(a)))));
 V p=anchor+min(1.292f,.349f*d)*tangent;
 // The front seam is at a=32. Taper the fold into the outer thigh and
 // the medial strip, moving only the first Bezier handle, not the weld.
 float fold=s(15.f,25.f,float(a))*s(38.f,32.f,float(a));
 p.y-=foldDepth*fold;
 V q=end-min(1.41f,.353f*d)*axis;
 float lateral=outer?s(.229f,.9f,abs(normal.x)):0.f;
 float gluteus=outer?s(.037f,-.861f,normal.z):0.f;
 float bulk=outer?.224f+.138f*lateral+.191f*gluteus:.238f;
 V roll=unit(normal+radial)*min(bulk,.126f*d);
 if(outer)roll=roll+V{sign*.118f,0,.07f}*bell((normal.z-.722f)/.239f);
 for(int i=0;i<join;i++){
 float t=float(i)/join,u=1-t;
 auto&pt=v[i*width+j];
 pt.p=anchor*(u*u*u)+3*u*t*(p*u+q*t)+end*(t*t*t)+roll*(16*u*u*t*t);
 if(i&&sign*pt.p.x<.044f*t)pt.p.x=sign*.044f*t;
 if(!i)pt.n=normal;
 }}
 for(int i=1;i<=join;i++)for(int j=0;j<=legs;j++){
 int at=i*width+j;
 V u=v[at+(j==legs?1-legs:1)].p-v[at+(j==0?legs-1:-1)].p;
 V d=v[at+width].p-v[at-width].p;
 V N=unit(cross(u,d));if(dot(N,N)>.3f)v[at].n=N;}
 }
};
}
