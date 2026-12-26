#pragma once
#include "digits.h"
#include "junction.h"
namespace palmSkin{
using Chain=Fingers::Chain;
// Shortest-arc rotation between two unit vectors.
inline V transport(V v,V from,V to){
 V axis=cross(from,to);
 return v+cross(axis,v)+cross(axis,cross(axis,v))/max(.0001f,1+dot(from,to));}
inline T limit(T hand,V arm){
 arm=unit(arm);V up=unit(hand.y);float theta=acosf(clamp(dot(arm,up),-1.f,1.f))/rad;
 if(theta<70)return hand;
 float maximum=70+11.5f*tanhf((theta-70)/11.5f);
 V tangent=unit(up-arm*dot(up,arm));if(dot(tangent,tangent)<.6f)tangent=unit(hand.z);
 V toward=arm*cosf(maximum*rad)+tangent*sinf(maximum*rad);
 return {transport(hand.x,up,toward),transport(hand.y,up,toward),transport(hand.z,up,toward),hand.o};}
struct Skin{
 static constexpr int n=96,m=36,stride=97,sections=36,rings=57;
 static constexpr int lo=10,hi=20,x0=68,x1=76;
 Batch::Section palm,tube[5];
 Junction surface;
 // Each digit ring follows the upper surface of the palm for 10
 // edges on both sides. The eight edges in between are shared webbing.
 // The thumb uses a separate 8 by 10 patch on the radial side.
 int join(int finger,int j)const{
 j%=sections;
 auto palmVertex=[&](int x,int y){return palm.base+y*stride+(x+n)%n;};
 if(finger==0){
 if(j<=5)return palmVertex(x1,15+j);
 if(j<=13)return palmVertex(x1+5-j,hi);
 if(j<=23)return palmVertex(x0,hi+13-j);
 if(j<=31)return palmVertex(x0+j-23,lo);
 return palmVertex(x1,lo+j-31);}
 int k=4-finger;
 if(j<=5)return palmVertex(15-10*k+j,m);
 if(j>=31)return palmVertex(15-10*k+j-36,m);
 if(j>=13&&j<=23)return palmVertex(28+10*k+(j-13),m);
 if(j<13){
 if(k==0)return palmVertex(20+j-5,m);
 return tube[finger].base+j;}
 if(k==3)return palmVertex(68+j-23,m);
 return tube[finger-1].base+36-j;}
 void build(Batch&b){
 palm=b.flexible("sculpted thenar and metacarpals",n,m);
 auto&shape=b.shapes[palm.shape];b.indices.resize(shape.first);
 for(int i=0;i<m;i++)for(int j=0;j<n;j++){
 if(j>=x0&&j<x1&&i>=lo&&i<hi)continue;
 unsigned a=unsigned(palm.base+i*stride+j),d=a+stride;
 b.indices.insert(b.indices.end(),{a,a+1,d,d,a+1,d+1});}
 shape.count=unsigned(b.indices.size())-shape.first;
 for(auto&finger:tube)finger=b.flexible("articulated finger",sections,rings);
 surface.strip(palm,5,m,[](int,int){return -1;},true,true,x0,x1,lo,hi);
 for(int j=0;j<5;j++)surface.strip(tube[j],0,13,[&](int i,int k){return i?-1:join(j,k);});
 surface.prepare();}
 static void normals(Vertex*start,int n,int lo,int hi,int extent){
 int stride=n+1;
 for(int i=lo;i<=hi;i++)for(int j=0;j<=n;j++){
 int a=i*stride+j;
 V da=start[a+(j==n?1-n:1)].p-start[a+(j==0?n-1:-1)].p;
 V db=start[i==extent?a:a+stride].p-start[i?a-stride:a].p;
 V norm=unit(cross(da,db));start[a].n=dot(norm,norm)<.3f?Y:norm;}}
 static V place(const Chain*p,int j,float z){
 // Dorsal and palmar anchor for each knuckle. Keep the interdigital
 // saddle below the MCP, with a continuous tangent as the fingers curl.
 int k=clamp(4-j,1,4);auto&q=p[k];
 V first=q.a,up=unit(q.c-q.a);
 float cup=saturate01((1.72f-first.y)*.77f);
 float x=(1.5f-(k-1))*.624f;
 first.x=mix(first.x,x,.733f);
 first.y=mix(first.y,k==4?1.386f:k==3?1.683f:1.879f,.578f);
 first.z=mix(first.z,.091f*abs(x)+.162f*cup,.62f);
 V width=transport(Z,Y,unit(mix(Y,up,.563f)));
 return first+width*((.364f-.049f*cup)*z)-up*.071f;}
 static float saturate01(float x){return sat(x);}
 static V web(const Chain*p,int k,float z){
 if(k==0)return place(p,0,z)-X*.302f;
 if(k==4)return place(p,3,z)+X*.302f;
 auto v=mix(place(p,k-1,z),place(p,k,z),.5f);
 v.y-=.151f+.188f*(1-z*z);
 return v;}
 static V crown(const Chain*p,int j){
 if(j>=20&&j<=28)return web(p,0,(j-24)*.25f);
 if(j>=68&&j<=76)return web(p,4,(72-j)*.25f);
 int x=j<=20?20-j:j<68?j-28:116-j;
 float z=j<=20||j>=76?-1.f:1.f;
 int k=clamp(x/10,0,3);float a=x*.1f-k;
 V u=web(p,k,z),v=web(p,k+1,z),m=place(p,k,z);
 return mix(u,v,a)+4*a*(1-a)*(m-(u+v)*.5f);}
 static V startCentre(V axis){return axis*(-.349f)+Y*.228f;}
 static V startNormal(V axis){return unit(axis*.615f+Y*.475f);}
 void palmMesh(Batch&b,const Chain*pose,V axis){
 Vertex*v=b.vertices.data()+palm.base;
 V center=startCentre(axis);
 V u=startNormal(axis),right=transport(X,Y,u),forward=transport(Z,Y,u);
 for(int j=0;j<=n;j++){
 auto&c=b.directions[palm.circle+j];float x=c[0],z=c[1];
 V tip=crown(pose,j==n?0:j);
 V start=center+right*(x*.754f)+forward*(z*.657f);
 V a=start+u*.567f+right*(x*.228f);
 V end=tip-unit(mix(Y,unit(tip-center),.145f))*.446f+Z*(z*.123f);
 for(int i=0;i<=m;i++){
 float t=float(i)/m,r=1-t;
 V p=start*(r*r*r)+3*r*t*(a*r+end*t)+tip*(t*t*t);
 float h=4*t*r;
 float thenar=bell((x-.638f)/.356f)*bell((t-.46f)/.233f);
 float hypothenar=bell((x+.613f)/.383f)*bell((t-.366f)/.29f);
 float line=bell((t-.659f+.159f*x)/.037f)*bell((x+.08f)/.72f);
 float flexor=.144f*thenar+.116f*hypothenar-.064f*line+.084f*x*x-.054f*bell(x/.43f);
 float tendon=.041f*cosf(11.12f*x)*bell((t-.732f)/.267f);
 float flare=.186f+.058f*bell((t-.42f)/.162f);
 p.x+=flare*h*x+.069f*h*thenar;
 p.z+=h*(.051f*x*x+z*(.117f+flexor*s(-.21f,.67f,z)+tendon));
 v[i*stride+j].p=p;}}
 normals(v,n,0,m,m);
 for(int f=1;f<=3;f++)for(int j=6;j<=12;j++){
 float z=(j-9)*.25f;
 b.vertices[tube[f].base+j].p=web(pose,4-f,z);}}
 // Interpolate a quadratic Bezier around each joint, with a variable
 // radius envelope on the inside of the flexion. The final eight rings
 // form a fingertip hemisphere; there are no separate phalange meshes.
 static V centerline(Chain q,float t,V& tangent){
 V u=unit(q.c-q.a),v=unit(q.d-q.c),w=unit(q.e-q.d);
 V a=q.c-u*(.417f*len(q.a-q.c)),b=q.c+v*(.483f*len(q.d-q.c));
 V d=q.d-v*(.485f*len(q.d-q.c)),e=q.d+w*(.497f*len(q.e-q.d));
 V p0=q.a,p1=a,p2=b;
 if(t<=.279f){tangent=u;return mix(q.a,a,t/.279f);}
 if(t<.527f){p0=a;p1=q.c;p2=b;t=ramp(.279f,.527f,t);}
 else if(t<.542f){tangent=v;return mix(b,d,ramp(.527f,.542f,t));}
 else if(t<.773f){p0=d;p1=q.d;p2=e;t=ramp(.542f,.773f,t);}
 else{tangent=w;return mix(e,q.e,ramp(.773f,.851f,t));}
 tangent=unit(mix(p1-p0,p2-p1,t));return mix(mix(p0,p1,t),mix(p1,p2,t),t);}
 void digit(Batch&b,int finger,const Chain&q){
 auto&part=tube[finger];auto*v=b.vertices.data()+part.base;
 float r=Fingers::radius(finger);
 V prior=finger?Y:X,back=finger?Z:Z;
 float arc1=sat(.5f-.5f*dot(unit(q.c-q.a),unit(q.d-q.c)));
 float arc2=sat(.5f-.5f*dot(unit(q.d-q.c),unit(q.e-q.d)));
 constexpr int ns=sections+1;
 for(int i=1;i<=rings;i++){
 float t=float(i)/rings;V up;
 V cen=centerline(q,t,up);
 // Spread a large rotation over both sides of the bend. In particular
 // a folded DIP on a short little finger must not cut into its pad.
 V upper=unit(q.c-q.a),lower=unit(q.d-q.c),last=unit(q.e-q.d);
 up=unit(mix(unit(mix(upper,lower,s(.209f,.567f,t))),last,s(.562f,.824f,t)));
 back=unit(transport(back,prior,up));prior=up;
 V lateral=unit(cross(up,back));back=unit(cross(lateral,up));
 float prox=bell((t-.397f)/.057f),dist=bell((t-.655f)/.054f);
 float cut=.061f*bell((t-.434f)/.019f)+.049f*bell((t-.707f)/.018f);
 float pad=.071f*bell((t-.805f)/.089f);
 float sharp=arc1*prox+arc2*dist;
 float tip=ramp(.851f,1,t)*PI*.5f;
 cen=cen+up*(.834f*r*sinf(tip));
 float radius=r*(1.028f-.207f*t-.083f*sharp+.073f*prox+.029f*dist-.114f*s(.413f,.203f,t))*max(0.f,cosf(tip));
 float flatten=.966f-.068f*t;
 for(int j=0;j<=sections;j++){
 auto&dir=b.directions[part.circle+j];float x=dir[0],z=dir[1];
 float in=s(-.18f,.761f,z),outside=s(.03f,-.86f,z);
 float nail=outside*s(.74f,.811f,t)*s(.967f,.884f,t)*bell(x/.644f);
 float flex=1-sharp*in*.368f-cut*in+pad*in+.084f*sharp*outside-.046f*nail;
 float radial=radius*(1+.023f*bell((t-.494f)/.127f)*cosf(5*x));
 V p=cen+lateral*(radial*x)+back*(radial*z*(flatten*flex));
 auto&pt=v[i*ns+j];pt.p=p;
 if(i==rings){pt.p=cen;pt.n=up;}}}
 for(int j=0;j<=sections;j++){
 int idx=join(finger,j);
 v[j].p=b.vertices[idx].p;
 auto toe=v[ns*13+j].p;
 V axis=unit(v[ns*14+j].p-toe);
 V u=finger?Y:unit(V{1,.42f,.145f});
 V delta=toe-v[j].p;
 V a=v[j].p+unit(unit(delta)+u*.464f)*(.37f*len(delta)),d=toe-axis*(.317f*len(delta));
 for(int k=1;k<13;k++){
 float t=k/13.f,r=1-t;
 v[k*ns+j].p=v[j].p*(r*r*r)+3*r*t*(r*a+t*d)+toe*(t*t*t);}}
 normals(v,sections,0,rings-1,rings);}
 int shift=0;
 void wrist(Batch&b,T chest,T frame,Batch::Section arm,V localAxis){
 if(arm.n!=n)throw runtime_error("forearm topology");
 auto*v=b.vertices.data()+arm.base;
 const int first=arm.m-11,head=first*stride;
 V armForward=unit(chest.rot(v[head+n/2].p-v[head].p));
 V armRight=unit(chest.rot(v[head+3*n/4].p-v[head+n/4].p));
 V normal=unit(frame.rot(startNormal(localAxis)));
 V front=frame.rot(transport(Z,Y,startNormal(localAxis)));
 V dir=unit(frame.rot(localAxis));
 V R=transport(armRight,dir,normal),F=transport(armForward,dir,normal);
 float twist=atan2f(dot(front,R),dot(front,F));
 int sign=dot(cross(frame.x,frame.y),frame.z)<0?-1:1;
 shift=int(roundf(twist*(n/(2*PI))));
 for(int j=0;j<=n;j++){
 int k=(n*2+n/2+sign*(j-n/2-shift))%n;
 auto&start=v[head+j];auto&end=b.vertices[palm.base+k];
 V goal=chest.unrot(frame(end.p)-chest.o);
 V outer=unit(chest.unrot(frame.rot(end.n)));
 V tangent=unit(chest.unrot(frame.rot(b.vertices[palm.base+stride+k].p-end.p)));
 V incoming=unit(start.p-v[head+j-stride].p);
 float dist=len(goal-start.p);
 V a=start.p+incoming*(dist*.372f),d=goal-tangent*(dist*.366f);
 for(int i=first+1;i<=arm.m;i++){
 float t=float(i-first)/(arm.m-first),r=1-t;
 auto&vertex=v[i*stride+j];
 vertex.p=start.p*(r*r*r)+3*t*r*(a*r+d*t)+goal*(t*t*t);
 if(i==arm.m)vertex.n=outer;}}
 normals(v,n,first,arm.m-1,arm.m);}
 void pose(Batch&b,T chest,T hand,float side,V armDirection,Chain*source,Batch::Section arm){
 T frame=hand*sc({-side,1,1});
 V local=unit(frame.unrot(armDirection));
 auto coord=[&](V p){return V{-side*p.x,p.y,p.z};};
 Chain joints[5];
 for(int i=0;i<5;i++){
 auto&q=source[i];joints[i]={coord(q.a),coord(q.c),coord(q.d),coord(q.e)};}
 palmMesh(b,joints,local);
 for(int j=0;j<5;j++)digit(b,j,joints[j]);
 surface.relax(b,7);
 wrist(b,chest,frame,arm,local);
 b.put(palm.shape,frame,Silver,white,side>0?9.f:8.f);
 for(int j=0;j<5;j++)b.put(tube[j].shape,frame,Silver,{.919f,.931f,.923f},float(10+(side>0?5:0)+j));}
};
}
