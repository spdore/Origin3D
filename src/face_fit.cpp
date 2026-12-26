#define CALIBRATE_FACE
#include "scene.h"
#include "least_squares.h"
#include "format.h"
using namespace Portrait;
using namespace fit;
#include "optical.h"
using namespace optical;
namespace {
struct Anchor{int frame;V ear,chin,crest;};
constexpr Anchor landmarks[]={
 {2118,{393,-7},{444,78},{}},{2125,{380,21},{425,102},{}},
 {2132,{369,37},{415,124},{453,4}},{2141,{354,59},{401,136},{445,13}},
 {2151,{345,68},{397,146},{441,21}},{2158,{341,75},{393,156},{437,24}},
 {2168,{340,79},{394,159},{435,27}},{2175,{342,81},{395,160},{438,30}},
 {2184,{349,79},{404,160},{445,30}},{2198,{365,74},{421,153},{460,29}},
 {2209,{378,72},{433,148},{472,26}}};
constexpr int dim=9;
struct Pose {
 Optics v;Keyframe p[size(landmarks)]{};
 explicit Pose(const Vec&x){
 v={float(.228+.156*x[0]),float(.023+.043*x[1]),float(.612+.065*x[2]),float(.314+.045*x[3]),float(.946+.091*x[4]),float(.427+.104*x[5]),float(.171+.091*x[6]),float(.036*x[7]),float(.179+.046*x[8])};
 for(int j=0;j<int(size(p));j++){
 auto a=x.data()+dim+6*j;
 p[j]={float(landmarks[j].frame),{float(a[0]*.216),float(a[1]*.218),float(a[2]*.303)},
 {float(a[3]*7.7),float(a[4]*7.7),float(a[5]*5.6)}};}}
 T transform(const Pair&pair)const{
 float f=float(pair.frame);auto q=sample(f,p,int(size(p)));
 float w=s(2099,2119,f);
 return adjust(pair.base,q.shift*w,q.rotate*w);}
};
void assess(const vector<Pair>&pairs,const Pose&m,bool print){
 auto ring=templateLens(m.v);
 ofstream out(print?"reports/eyes-fit.csv":"reports/eyes-start.csv");
 out<<"frame,eye,cx,cy,major,minor,angle,px,py,len,width,theta,error,error_angle\n";
 double num[2]{},dist[2]{},ang[2]{},sizeError[2]{};
 for(auto&pair:pairs){
 T frame=m.transform(pair);
 for(int k=0;k<2;k++){
 auto a=pair.eye[k],b=project(pair,frame,ring,k);if(!a.area)continue;
 float d=len(a.c-b.c),da=diff(a.angle,b.angle);
 out<<pair.frame<<","<<k<<","<<a.c.x<<","<<a.c.y<<","<<a.major<<","<<a.minor<<","<<a.angle<<","<<b.c.x<<","<<b.c.y<<","<<b.major<<","<<b.minor<<","<<b.angle<<","<<d<<","<<da<<"\n";
 int g=pair.frame%3==1;num[g]++;dist[g]+=d*d;ang[g]+=da*da;
 sizeError[g]+=abs(a.major-b.major)+abs(a.minor-b.minor);
 }}
 for(int k=0;k<2;k++)cout<<(k?"interleaved ":"fit ")<<num[k]<<" centers RMS "<<sqrt(dist[k]/max(1.,num[k]))<<"px angle "<<sqrt(ang[k]/max(1.,num[k]))<<" axes MAE "<<sizeError[k]/max(1.,num[k])*.5<<endl;}
}
int main()try{
 Scene scene;
 ifstream raw("work/source.yuv",ios::binary);vector<Byte> buffer(Raw);
 vector<Pair> pairs;
 for(int f=2114;f<2210;f++){
 raw.seekg(I(f)*Raw);
 if(!raw.read((char*)buffer.data(),Raw))throw runtime_error("source.yuv");
 scene.evaluate(float(f));auto&o=scene.b.items[scene.hero.helmet.skin].at(0);
 Pair a{f,T{o.x.a,o.y.a,o.z.a,o.o.a},View(scene.cam)};
 collect(a,buffer.data());
 for(const auto&q:landmarks)if(q.frame==f){a.ear=q.ear;a.chin=q.chin;a.crest=q.crest;}
 pairs.push_back(a);}
 Vec x(dim+6*size(landmarks));
 assess(pairs,Pose(x),false);
 auto objective=[&](const Vec&v){
 Errors add;Pose m(v);auto ring=templateLens(m.v);
 for(double d:v)add(.883*d);
 for(int i=0;i<int(size(m.p))-1;i++)for(int j=0;j<6;j++){
 int a=dim+6*i+j;double speed=(v[a+6]-v[a])/(m.p[i+1].f-m.p[i].f);
 add(12.*speed);
 if(i>0)add((speed-(v[a]-v[a-6])/(m.p[i].f-m.p[i-1].f))*32.);}
 add(100*max(0.f,m.v.spread+m.v.width-1.704f));
 add(50*max(0.f,.046f-m.v.depth));
 for(auto&pair:pairs){
 T h=m.transform(pair);
 auto mark=[&](V xyz,V target,float sigma){
 if(target.x==0)return;
 V delta=pair.camera.project(h(xyz))-target;add.robust(delta.x/sigma,3);add.robust(delta.y/sigma,3);};
 mark({-1.966f,.11f,-.346f},pair.ear,1.77f);
 mark({0,-2.534f,1.431f},pair.chin,2.19f);
 mark({0,2.84f,.466f},pair.crest,1.937f);
 if(pair.frame%3==1)continue;
 for(int k=0;k<2;k++){
 auto a=pair.eye[k],b=project(pair,h,ring,k);
 if(a.area<=0)continue;
 add.robust((a.c.x-b.c.x)/1.25f,2.8);add.robust((a.c.y-b.c.y)/1.25f,2.8);
 add.robust((a.major-b.major)/1.663f,2.1);
 add.robust((a.minor-b.minor)/1.289f,2.1);
 add.robust(diff(a.angle,b.angle)/6.62f,2.289);}}
 return add;};
 auto result=solve(x,objective,38,.002,2);Pose p(result);
 assess(pairs,p,true);
 auto&b=p.v;ofstream o("work/face_keys.h");
 o<<fixed<<setprecision(8)<<"#pragma once\nstatic constexpr Optics glass{"<<b.slope<<"f,"<<b.camber<<"f,"<<b.width<<"f,"<<b.height<<"f,"<<b.spread<<"f,"<<b.lift<<"f,"<<b.oval<<"f,"<<b.wrap<<"f,"<<b.depth<<"f};\nstatic constexpr Keyframe keys[]={\n";
 for(auto&q:p.p){o<<"{"<<q.f<<"f,";fit::write(o,q.shift);o<<",";fit::write(o,q.rotate);o<<"},\n";}
 o<<"};\n";
 if(!o)throw runtime_error("write");
}catch(const exception&e){cerr<<e.what();return 1;}
