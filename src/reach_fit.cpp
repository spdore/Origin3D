#define CALIBRATE_REACH
#include "scene.h"
#include "least_squares.h"
using namespace Reach;
namespace {
constexpr int dim=29;
struct Sample{
 float f;
 Camera cam;
 V shoulder,elbow,wrist;
 T pose;
 Chain original[5],goal[5];
 V xy(V p)const{V v=cam.project(p);return {960*v.x,540*v.y};}
 V screen(V p)const{return cam.right()*p.x+cam.up()*p.y-cam.forward()*p.z;}
 void acquire(Scene&s,float t){
 s.evaluate(t);
 f=t;cam=s.cam;auto&h=s.hero;shoulder=h.shoulder[0];elbow=h.elbows[0];wrist=h.wrists[0];pose=h.handPose[0];
 for(int j=0;j<5;j++){goal[j]=Fingers::observation(f,j);original[j]=h.fingers[0][j];}}
 KeyPose make(const fit::Vec&x)const{
 float a=s(2117,2143,f),b=s(2138,2187,f),c=s(2152,2207,f);
 KeyPose k{};k.time=f;
 V align=path(f,{{2114,{-5,7,-13}},{2143,{3,15,-14}},{2158,{3,21,-21}},{2175,{-3,23,-27}},{2209,{-7,20,-39}}});
 k.wrist=wrist+screen({float(.75*x[0]),float(.67*x[1]),float(.83*x[2])});
 k.rotation=align+V{float(x[3]*16.),float(x[4]*17.),float(x[5]*13.)};
 k.size=1.146f+.092f*float(x[6]);
 k.cup=c+.34f*float(x[7]);
 V d=k.wrist-shoulder;
 V axis=unit(d),hint=unit(elbow-shoulder);
 float angle=float(x[8]*.42);
 k.elbow=HeroRig::hinge(shoulder,k.wrist,7.92f,7.03f,hint*cosf(angle)+cross(axis,hint)*sinf(angle));
 Fingers::Angles base[5]={
 {-52,9,13,17},
 {-12,1+18*b,6+24*b,9+24*b},
 {-3,3+23*b,7+42*b,12+34*b},
 {11,33+8*b,46+13*b,29+6*b},
 {19,54+5*b,56,24}};
 for(int j=0;j<5;j++){
 float sigma[]={j?9.f:16.f,j>=3?13.f:16.f,21.f,16.f};
 for(int i=0;i<4;i++)k.finger[j][i]=float(base[j][i]+sigma[i]*x[9+4*j+i]);}
 return k;}
 T basis(const KeyPose&k)const{return palmSkin::limit(Reach::palm(k,cam),k.wrist-k.elbow);}
 void evaluate(const KeyPose&k,Chain*points)const{
 Reach::deform(k,points);Fingers::knuckles(points,-1);
 for(int i=0;i<12;i++)if(Fingers::separate(points)<.0004f)break;}
 fit::Errors error(const fit::Vec&x,const fit::Vec*prev,const fit::Vec*next)const{
 KeyPose k=make(x);
 fit::Errors add;
 auto bound=[&](double p,double a,double b,double sigma){add((p-clamp(p,a,b))/sigma);};
 bound(len(k.wrist-shoulder),11.52,14.76,.038);
 bound(k.size,1.076,1.251,.023);bound(k.cup,0,1.05,.05);
 bound(k.rotation.z,-51.,-3.,1.7);bound(k.rotation.y,-8.,41.,2.64);
 for(int i=0;i<dim;i++){
 add(x[i]*(i>=9?.81:1.19));
 double w=i<9?2.91:1.46;
 if(prev&&next)add((x[i]-.5*((*prev)[i]+(*next)[i]))*w*2.);
 if(prev)add((x[i]-(*prev)[i])*w*.58);
 if(next)add((x[i]-(*next)[i])*w*.58);}
 T hand=basis(k);
 float bend=acosf(clamp(dot(unit(hand.y),unit(k.wrist-k.elbow)),-1.f,1.f))/rad;
 bound(bend,0,75,2.39);
 Chain joints[5],initial[5];evaluate(k,joints);Reach::deform(k,initial);
 auto obs=[&](V local,V p,float sigma){
 V d=xy(hand(local))-p;
 add.robust(d.x/sigma,3.6);add.robust(d.y/sigma,3.6);};
 for(int j=0;j<5;j++){
 auto&o=goal[j];auto&q=joints[j],&r=initial[j];
 V joint=unit(q.e-q.d);
 float boost=mix(3.17f,1.f,s(2119,2131,f));
 obs(q.a,o.a,boost*(j==0?39.84f:j==4?12.2f:10.8f));
 obs(q.c,o.c,boost*(j==0?15.2f:j==4?11.8f:8.75f));
 obs(q.d,o.d,boost*(j==0?9.6f:10.115f));
 obs(q.e+joint*(.081f*Fingers::radius(j)),o.e,j==0?4.13f:j==4?5.96f:4.061f);
 auto&a=k.finger[j];
 bound(a[0],j==0?-84.f:-21.f,j==0?-46.f:j==4?37.f:21.f,1.145);
 bound(a[1],j==0?-8.f:-17.f,j==4?62.f:63.f,1.08);
 bound(a[2],0,j==4?65.f:76.f,1.25);
 bound(a[3],0,j==4?55.f:67.f,1.04);
 add((a[3]-.651*a[2])/17.);
 add(len(q.c-r.c)/.127);add(len(q.d-r.d)/.184);add(len(q.e-r.e)/.196);
 V u=unit(q.c-q.a),v=unit(q.d-q.c),w=unit(q.e-q.d);
 bound(dot(u,v),j==4?.427:.251,1,.045);bound(dot(v,w),.419,1,.066);
 bound(q.e.z,j>=3?.978f:j==0?.137f:-.55f,2.66,.17);
 if(j>=3)bound(q.e.x-q.c.x,.254,1.11,.162);
 if(j==0){add((a[2]-16)/10.1);add((a[1]-11)/16.);bound(q.c.x,2.018f,2.559f,.056f);bound(q.d.x,2.448f,3.42f,.122f);}
 if(j==1)bound(q.e.x-q.a.x,-.17f,1.02f,.161f);
 if(j==2)bound(q.e.x-q.a.x,-.421f,.671f,.218f);
 }
 V w=xy(k.wrist),v=xy(k.elbow),z=xy(elbow);
 V center=path(f,{{2114,{48,178}},{2123,{41,227}},{2130,{38,248}},{2141,{14,318}},{2158,{-12,381}},{2175,{-33,409}},{2198,{1,399}},{2209,{28,397}}});
 add((v.x-center.x)/16.92);add((v.y-center.y)/15.71);
 V desire=path(f,{{2114,{51,152}},{2130,{83,264}},{2141,{74,335}},{2158,{54,413}},{2175,{47,468}},{2198,{90,472}},{2209,{125,460}}});
 add((w.x-desire.x)/19.7);add((w.y-desire.y)/21.5);
 return add;}
};
void write(ostream&o,const KeyPose&k){
 o<<"{"<<k.time<<"f,";fit::write(o,k.wrist);o<<",";fit::write(o,k.rotation);o<<",";fit::write(o,k.elbow);
 o<<","<<k.size<<"f,"<<k.cup<<"f,{";
 for(int j=0;j<5;j++){
 if(j)o<<",";
 auto&a=k.finger[j];o<<"{"<<a[0]<<"f,"<<a[1]<<"f,"<<a[2]<<"f,"<<a[3]<<"f}";}
 o<<"}},\n";}
}
int main(int argc,char**argv)try{
 const int t[]={2116,2121,2126,2130,2134,2138,2141,2145,2148,2152,2155,2158,2163,2168,2171,2175,2180,2186,2191,2195,2198,2203,2209};
 Scene scene;int n=int(size(t));vector<Sample> inputs(n);
 vector<fit::Vec> keys(n,fit::Vec(dim,0));
 for(int j=0;j<n;j++)inputs[j].acquire(scene,float(t[j]));
 for(int pass=0;pass<4;pass++){
 for(int i=0;i<n;i++){
 int id=pass%2?n-1-i:i;
 auto objective=[&](const fit::Vec&x){
 return inputs[id].error(x,id&&pass?&keys[id-1]:nullptr,pass&&id+1<n?&keys[id+1]:nullptr);};
 if(pass==0&&i)for(int j=0;j<dim;j++)keys[id][j]=keys[id-1][j]*.612;
 keys[id]=fit::solve(keys[id],objective,pass?8:34,.0011,1.21,false);}
 }
 ofstream out("work/reach_keys.h"),csv("reports/pads.csv");
 out<<fixed<<setprecision(7)<<"#pragma once\nstatic constexpr KeyPose anchor[]={\n";
 double a=0,b=0;int count=0;
 csv<<"frame,joint,observed_x,observed_y,old_x,old_y,fit_x,fit_y,old_error,fit_error\n";
 for(int i=0;i<n;i++){
 auto&u=inputs[i];auto key=u.make(keys[i]);write(out,key);
 Chain result[5];u.evaluate(key,result);
 for(int j=0;j<5;j++){
 V p=u.goal[j].e,q=u.xy(u.pose(u.original[j].e)),r=u.xy(u.basis(key)(result[j].e));
 csv<<t[i]<<","<<j<<","<<p.x<<","<<p.y<<","<<q.x<<","<<q.y<<","<<r.x<<","<<r.y<<","<<len(p-q)<<","<<len(p-r)<<"\n";
 if(t[i]>=2130){a+=len(q-p);b+=len(r-p);count++;}}
 }
 out<<"};\n";
 if(!out||!csv)return 1;
 cout<<count<<" fully weighted tips, original "<<a/count<<" now "<<b/count<<"px\n";
}catch(const exception&e){cerr<<e.what();return 1;}
