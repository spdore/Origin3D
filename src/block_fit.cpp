#include "scene.h"
#include "least_squares.h"
struct Skyline{
 int f;
 V a,b,c,d,g,l,r,e,j,k,top,corner,mast;
};
// The near edge, roof line, terrace and step-backs are common 3D
// architectural landmarks. 992 x 558 inspection coordinates.
constexpr Skyline sampled[]={
 {2106,{719,24},{795,96},{756,228},{837,257},{645,62},{623,69},{},{},{},{958,429},{655,380},{619,410},{617,387}},
 {2141,{685,44},{760,108},{737,339},{826,368},{612,82},{592,90},{531,144},{506,184},{778,337},{935,444},{605,424},{567,461},{566,433}},
 {2175,{672,53},{749,119},{726,350},{817,384},{600,90},{580,100},{519,153},{495,190},{764,351},{907,453},{590,448},{549,486},{548,457}},
 {2198,{671,57},{748,124},{726,354},{816,385},{598,93},{578,101},{517,154},{494,193},{762,353},{905,455},{588,450},{548,489},{547,458}}};
struct Blueprint{
 V pivot;
 float yaw,w,d,h,base;
 float left,fwd,right,wingWidth,wingInset,wingHeight,coreWidth,coreSide,coreH,roof;
 V brick;
 float plan,alt,width,depth;
 Blueprint(const fit::Vec &x){
 auto p=[&](int i){return float(x[i]);};
 pivot=Survey::office.world()({-4,0,6})+V{3*p(0),0,4*p(1)};
 yaw=39.51f+p(2)*11;w=10.1f+2*p(3);d=14.29f+3*p(4);h=60.7f+6*p(5);base=34.3f+4*p(6);
 left=7.28f+2*p(7);fwd=8.12f+2*p(8);right=19.3f+4*p(9);
 wingWidth=4.36f+1.4f*p(10);wingInset=2.07f+2*p(11);wingHeight=58.1f+4*p(12);
 coreWidth=2.657f+1.14f*p(13);coreSide=1.86f+p(14);coreH=56.6f+3*p(15);roof=3.6f+1.4f*p(16);
 brick=Survey::brick.world()({9,0,8.92f})+V{2*p(17),0,5*p(18)};
 plan=-19+14*p(19);alt=28.91f+4*p(20);width=2.11f+.75f*p(21);depth=2.63f+.73f*p(22);}
 T set()const{return tr(pivot)*ry(yaw);}
 T corner()const{return tr(brick)*ry(plan);}
};
struct Shots{
 Camera v[size(sampled)];
 Shots(){Scene sc;for(int i=0;i<int(size(sampled));i++){sc.evaluate(float(sampled[i].f));v[i]=sc.cam;}}
 fit::Errors residual(const fit::Vec&x,bool show=false){
 Blueprint b(x);fit::Errors e;for(double d:x)e(.91*d);
 for(int i=0;i<int(size(sampled));i++){
 auto&u=sampled[i];T t=b.set(),q=b.corner();
 auto observe=[&](V p,V target,float sigma=3.f){
 if(target.x==0)return;
 auto d=v[i].project(p);float x=d.x*992,y=d.y*558;
 if(show)cout<<" "<<lround(x)<<","<<lround(y);
 e.robust((x-target.x)/sigma,2.1);e.robust((y-target.y)/sigma,2.1);};
 if(show)cout<<u.f;
 observe(t({0,b.h,0}),u.a,2);observe(t({b.w,b.h,0}),u.b,3);
 if(i){observe(t({0,b.base+.54f,0}),u.c,4);observe(t({b.w,b.base,0}),u.d,4);}
 observe(t({-b.wingWidth,b.wingHeight,-b.wingInset}),u.g,2.8f);
 observe(t({-b.wingWidth,b.wingHeight,-b.wingInset-b.coreSide}),u.l,3.12f);
 observe(t({-b.wingWidth,b.wingHeight,-b.d}),u.r,4.8f);
 observe(t({-b.wingWidth-b.coreWidth,b.coreH,-b.d-b.roof}),u.e,6.9f);
 observe(t({-b.left,b.base,b.fwd}),u.j,2.98f);
 observe(t({b.right-b.left,b.base,b.fwd}),u.k,4.89f);
 observe(q({b.width,b.alt+b.depth,0}),u.top,5.6f);
 observe(q({0,b.alt,0}),u.corner,4.26f);
 observe(q({0,b.alt+b.depth*.768f,0}),u.mast,7.45f);
 if(show)cout<<endl;}
 e(max(0.f,2.f-b.left)/.16f);e(max(0.f,1.f-b.fwd)/.16f);e(max(0.f,1.f-b.wingInset)/.36f);
 e(max(0.f,b.w+b.left-b.right)/.26f);e(max(0.f,-b.coreWidth)/.16f);
 return e;}
};
int main(){
 Shots set;
 auto x=fit::solve(fit::Vec(23),[&](const fit::Vec&z){return set.residual(z);},55);
 set.residual(x,true);Blueprint b(x);
 ofstream o("work/block_keys.h");o<<fixed<<setprecision(6)<<"#pragma once\nnamespace Atrium{\nconstexpr V pivot=";fit::write(o,b.pivot);o<<";\nconstexpr V officeCorner=";fit::write(o,b.brick);o<<";\n";
 #define save(x) o<<"constexpr float "<<#x<<"="<<b.x<<"f;\n";
 save(yaw)save(w)save(d)save(h)save(base)save(left)save(fwd)save(right)
 save(wingWidth)save(wingInset)save(wingHeight)save(coreWidth)save(coreSide)save(coreH)save(roof)
 save(plan)save(alt)save(width)save(depth)
 #undef save
 o<<"}\n";return !o;}

