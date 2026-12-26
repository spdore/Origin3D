#include "survey.h"
#include <sstream>
using namespace Survey;
// Pixel-space static observations. Emission, angular silhouette and
// perspective correspondences measured in the 960 x 540 inspection plane.
struct Anchor{
 int frame;
 V gem,eyeA,eyeB,temple,chin,crest,clavicle,shoulder,waist;
 V peak,glint,farEdge,upperRight,podium,brick;
};
static constexpr Anchor target[]={
 {2106,{429,113},{},{},{},{469,39},{},{436,76},{557,112},{408,322},{697,25},{624,65},{547,142},{771,100},{774,308},{603,365}},
 {2118,{389,172},{451,-6},{495,21},{393,-7},{444,78},{},{415,119},{532,193},{350,397},{684,31},{610,71},{524,152},{755,107},{772,315},{586,382}},
 {2125,{372,201},{438,15},{481,41},{380,21},{425,102},{},{393,147},{512,211},{320,431},{676,36},{602,78},{515,159},{747,111},{763,318},{567,391}},
 {2132,{356,228},{425,30},{469,53},{369,37},{415,124},{453,4},{382,174},{495,232},{307,463},{670,40},{594,81},{509,159},{741,111},{760,325},{559,396}},
 {2141,{341,261},{413,44},{458,72},{354,59},{401,136},{445,13},{369,198},{483,256},{283,510},{664,44},{590,86},{504,160},{734,115},{753,330},{551,404}},
 {2151,{331,289},{407,53},{452,78},{345,68},{397,146},{441,21},{358,220},{483,283},{267,542},{659,47},{585,91},{502,158},{732,118},{749,337},{545,418}},
 {2158,{322,305},{402,57},{449,85},{341,75},{393,156},{437,24},{352,230},{479,299},{},{655,50},{584,92},{500,156},{730,118},{745,337},{543,422}},
 {2168,{321,319},{400,62},{449,89},{340,79},{394,159},{435,27},{351,237},{480,308},{},{653,52},{581,96},{498,157},{727,119},{744,339},{539,425}},
 {2175,{326,325},{402,63},{453,90},{342,81},{395,160},{438,30},{357,241},{488,314},{},{650,53},{581,99},{497,155},{725,120},{741,342},{537,430}},
 {2184,{333,321},{409,63},{458,89},{349,79},{404,160},{445,30},{366,240},{493,315},{},{650,54},{580,99},{497,154},{724,121},{741,343},{535,431}},
 {2198,{352,306},{426,61},{473,86},{365,74},{421,153},{460,29},{384,232},{508,299},{},{649,55},{579,99},{496,154},{724,122},{740,344},{534,432}},
 {2209,{367,290},{440,56},{485,80},{378,72},{433,148},{472,26},{402,221},{518,293},{},{649,55},{579,99},{496,154},{724,122},{740,344},{533,434}}
};
constexpr int frames=int(size(target)),base=11,stride=11,N=base+stride*frames;
using Xs=array<double,N>;
struct Design{
 SetFit office,brick;
 V mount;
 CameraPose keys[frames];
 Design(const Xs&x){
 auto D=[&](int i){return float(x[i]);};
 office={{25.2f+D(0)*4,0,-56.1f+D(1)*7},39+14*D(2),{.621f+.17f*D(3),.8f+.073f*D(4),.886f+.211f*D(5)}};
 brick={{-.18f+D(6)*3,0,-31+6*D(7)},-19,{.817f,1+.081f*D(8),.716f}};
 mount={.31f+.41f*D(9),-.35f+.59f*D(10),.06f};
 for(int k=0;k<frames;k++){
 float f=float(target[k].frame),a=s(2103,2179,f),b=s(2100,2154,f);
 int j=base+stride*k;
 keys[k]={f,{mix(3.86f,5.16f,a)+3.17f*D(j),mix(13.58f,21.f,a)+3.93f*D(j+1),mix(19.2f,25.2f,a)+4.43f*D(j+2)},
 815.f+181.f*a+D(j+3)*172.f,D(j+4)*6.f,
 {6-4*a+7*D(j+5),2+3*a+8*D(j+6),-4-5*a+6*D(j+7)},
 {6+3*a+D(j+8)*8.f,14+17*b+9*D(j+9),2+7*D(j+10)}};
 }}
};
struct Loss{
 vector<double> r;double sum=0;bool show;
 void add(double a){r.push_back(a);sum+=a*a;}
 Loss(const Xs&x,bool emit=false):show(emit){
 Design design(x);
 for(int i=0;i<N;i++)add(x[i]*(i<base?1.37:.55));
 for(int i=0;i<frames;i++){
 auto&key=design.keys[i];auto&a=target[i];float f=key.time;
 auto ang=key.chest,h=key.look;
 V center={0,path(f,{{2080,{19.65f}},{2100,{19.65f}},{2180,{19.45f}},{2210,{19.12f}}}).x,0};
 T torso=tr(center)*ry(1+ang.y)*rx(ang.x)*rz(ang.z);
 T mask=torso*tr(design.mount+V{0,16.5f,0})*ry(h.y)*rx(h.x)*rz(h.z)*tr({0,2.13f,.32f})*sc({.827f,.861f,.863f});
 V gem=torso({0,10.759f,3.18f});
 Camera cam=principal(key.eye,gem,a.gem,key.focal,key.roll);
 if(show)cout<<a.frame;
 auto obs=[&](V p,V target,float std){
 if(target.x==0)return;
 V w=cam.project(p);float x=w.x*960,y=w.y*540;
 if(show)cout<<" "<<lround(x)<<","<<lround(y);
 add((x-target.x)/std);add((y-target.y)/std);};
 obs(mask({-.941f,.427f,1.821f}),a.eyeA,3.6f);
 obs(mask({.941f,.427f,1.821f}),a.eyeB,3.6f);
 obs(mask({-1.912f,.073f,-.326f}),a.temple,5.f);
 obs(mask({0,-2.529f,1.448f}),a.chin,5.3f);
 obs(mask({0,2.842f,.476f}),a.crest,4.7f);
 obs(torso({0,12.918f,1.88f}),a.clavicle,6.79f);
 obs(torso({4.39f,11.72f,0}),a.shoulder,9.4f);
 obs(torso({0,3.746f,2.25f}),a.waist,12.34f);
 T block=design.office.world();
 obs(block({-4,89,6}),a.peak,3.45f);
 obs(block({-11.42f,85.2f,3.71f}),a.glint,11.4f);
 obs(block({-12,85,-11.5}),a.farEdge,12.1f);
 obs(block({14,89,6}),a.upperRight,9.41f);
 obs(block({-17,50.2f,15.5f}),a.podium,6.14f);
 obs(design.brick.world()({9,32.73f,8.92f}),a.brick,7.8f);
 if(show)cout<<endl;
 float q=cam.project(torso({-4.39f,11.72f,0})).z;
 add(max(0.f,20.1f-q)/1.37f);
 V plane=path(f,{{2090,{-.103f,.187f,14.11f}},{2118,{.03f,.337f,14.27f}},{2131,{.059f,.482f,14.319f}},{2147,{.046f,.64f,14.424f}},{2158,{.027f,.731f,14.288f}},{2175,{.035f,.802f,14.191f}},{2190,{.064f,.797f,14.233f}},{2210,{.099f,.782f,14.32f}}});
 V wrist=cam.solveWrist(torso({-4.39f,11.72f,0}),plane);
 float scale=key.focal/cam.project(wrist).z;
 float approx=mix(74,83,s(2106,2175,f));
 add((scale-approx)/3.1f);
 add(max(0.f,-design.mount.y-1.02f)/.086f);
 add(max(0.f,key.chest.x-15.f)/1.76f);
 add(max(0.f,key.eye.z-26.78f)/.91f);
 add(max(0.f,16.1f-key.eye.y)/1.21f);
 add((key.roll+3.3f)/5.f);
 add(max(0.f,15.f-key.eye.z)/.5f);
 add(max(0.f,9.7f-key.eye.y)/.6f);
 // Penalize changes of velocity, not large, deliberately accelerating travel.
 if(i>0)for(int j=0;j<stride;j++){
 int offset=base+i*stride+j;
 float step=float(a.frame-target[i-1].frame);
 auto v=(x[offset]-x[offset-stride])*10/step;
 add(v*(j<5?2.17:1.371));
 if(i>1){
 float dt=float(target[i-1].frame-target[i-2].frame);
 auto last=(x[offset-stride]-x[offset-2*stride])*10/dt;
 add((v-last)*(j<5?5.117:2.61));}}
 }}
};
void vectorOut(ostream&o,V p){o<<"{"<<p.x<<"f,"<<p.y<<"f,"<<p.z<<"f}";}
int main(){
 Xs x{};double step=.001,lambda=8;
 vector<Xs> normal(N);
 for(int it=0;it<64;it++){
 Loss r(x);vector<vector<double>> J(N);
 for(int j=0;j<N;j++){
 Xs u=x;u[j]+=step;
 J[j]=Loss(u).r;
 for(size_t k=0;k<r.r.size();k++)J[j][k]=(J[j][k]-r.r[k])/step;}
 Xs b{};
 for(int j=0;j<N;j++){
 b[j]=-inner_product(J[j].begin(),J[j].end(),r.r.begin(),0.);
 for(int k=0;k<=j;k++)normal[j][k]=normal[k][j]=inner_product(J[j].begin(),J[j].end(),J[k].begin(),0.);
 normal[j][j]+=lambda*(1+normal[j][j]*.008);}
 for(int j=0;j<N;j++){
 for(int a=j+1;a<N;a++){
 double d=normal[a][j]/normal[j][j];b[a]-=b[j]*d;
 for(int k=j+1;k<N;k++)normal[a][k]-=d*normal[j][k];}}
 for(int i=N-1;i>=0;i--){
 for(int k=i+1;k<N;k++)b[i]-=normal[i][k]*b[k];
 b[i]/=normal[i][i];}
 auto u=x;for(int i=0;i<N;i++)u[i]+=b[i];
 double e=Loss(u).sum;
 if(e<r.sum){lambda*=.61;x=u;}else lambda*=3.18;
 if(it%10==0)cout<<it<<" loss "<<r.sum<<" damping "<<lambda<<endl;
 if(lambda>1e9)break;
 }
 Loss final(x,true);
 Design d(x);
 ofstream o("work/survey_keys.h");o<<fixed<<setprecision(6)<<"#pragma once\nnamespace Survey{\n";
 auto block=[&](const char*label,SetFit b){
 o<<"constexpr SetFit "<<label<<"={";vectorOut(o,b.center);o<<","<<b.yaw<<"f,";vectorOut(o,b.size);o<<"};\n";};
 block("office",d.office);block("brick",d.brick);
 o<<"constexpr V mount=";vectorOut(o,d.mount);
 o<<";\nconstexpr CameraPose keys[]={\n";
 for(auto&a:d.keys){
 o<<"{"<<a.time<<"f,";vectorOut(o,a.eye);o<<","<<a.focal<<"f,"<<a.roll<<"f,";vectorOut(o,a.chest);o<<",";vectorOut(o,a.look);o<<"},\n";}
 o<<"};\nconstexpr Key gems[]={\n";
 for(auto&a:target){o<<"{"<<float(a.frame)<<"f,";vectorOut(o,a.gem);o<<"},\n";}
 o<<"};\n}\n";return !o;
}
