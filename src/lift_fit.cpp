#define FIT_LIFT
#include "lift.h"
#include "survey.h"
#include "survey_keys.h"
#include "hero.h"
#include "least_squares.h"
namespace liftFit{
using namespace Lift;
constexpr State prior[]={
 {1950,{-8.1f,1.31f,19.4f},-4,3,521,13,{5,-17,-4},19.13f},
 {1966,{-8.4f,1.56f,18.3f},-2,9,522,12,{5,-17,-4},19.14f},
 {1978,{-8.4f,1.9f,17.6f},.1f,14,530,10,{5,-16,-4},19.15f},
 {1991,{-7.84f,2.32f,16.7f},4,20,542,8.54f,{5,-16,-4},19.16f},
 {2002,{-7.24f,2.8f,16},5,23.1f,559,6.5f,{5,-16,-4},19.2f},
 {2012,{-6.52f,3.4f,15.37f},6,26.8f,566,5.5f,{5,-16,-4},19.22f},
 {2021,{-5.14f,3.98f,14.69f},4,30,560,4.66f,{5,-15,-4},19.25f},
 {2031,{-3.3f,4.61f,14.1f},.6f,33.4f,546,3.6f,{5,-15,-4},19.3f},
 {2041,{-1.74f,5.52f,13.87f},-4,36.6f,522,2.7f,{5,-15,-4},19.35f},
 {2051,{-.52f,6.69f,14.43f},-6,38.1f,508,1.9f,{6,-14,-4},19.4f},
 {2061,{.46f,7.79f,15.4f},-7,38.1f,493,1,{6,-13,-4},19.5f},
 {2071,{1.18f,9.11f,16.72f},-7,36.7f,479,.5f,{6,-10,-4},19.58f},
 {2081,{1.94f,10.74f,18.73f},-6,34,473,.6f,{6,-7,-3},19.62f},
 {2091,{2.45f,13.02f,20.98f},-3.8f,29.5f,481,1.2f,{6,-3,-3},19.64f},
 {2101,{2.14f,15.4f,22.8f},.23f,25.7f,490,1.56f,{5.72f,1.26f,-2.57f},19.65f},
 {2106,{1.702622f,16.688803f,23.420139f},2.12f,24.04f,495.43f,1.37224f,{5.5854f,3.7044f,-2.3434f},19.65f}
};
constexpr int n=int(size(prior)),d=11,base=12;
struct Landmarks{V ankle,toe,tibia,knee,crotch,hipL,hipR,waist,gem,shoulder,ear;};
struct City{V brick,signL,bend,tower,glint,white,hotel,red;};
struct Sample{Landmarks actor;City city;vector<V> contour;vector<V> other{};};
// Inspection plane, 576 x 324. Contour samples are tangency constraints,
// not an animation silhouette. Every residual projects an actual posed limb.
const Sample marks[]={
 {{{309,151},{208,207}},{{},{},{521,112},{},{},{320,48},{231,0}},{{332,3},{320,55},{296,120},{417,4},{386,59},{333,158}}},
 {{{294,217},{158,310}},{{},{},{511,157},{},{},{315,91},{235,6}},{{368,1},{336,73},{301,142},{273,187},{467,3},{403,83},{351,175},{323,218}}},
 {{{266,259},{111,370}},{{},{},{503,209},{},{},{301,128},{225,45}},{{370,2},{339,76},{306,150},{251,234},{466,3},{407,89},{357,159},{293,251}}},
 {{ {},{},{},{},{},{},{},{},{},{},{}},{{490,34},{389,27},{494,264},{},{},{292,161},{211,85},{194,16}},{{333,1},{287,65},{250,140},{192,223},{126,302},{423,1},{368,88},{303,162},{242,224},{184,288},{148,321}}},
 {{ {},{},{},{},{},{},{},{},{},{},{}},{{483,65},{391,56},{487,291},{},{},{285,190},{199,116},{183,46}},{{299,1},{247,68},{203,141},{150,220},{89,317},{412,7},{353,63},{303,155},{232,224},{153,319}}},
 {{ {},{},{},{},{360,14},{},{},{},{},{},{}},{{474,90},{384,79},{476,309},{},{},{281,213},{181,136},{170,72}},{{249,0},{211,69},{157,139},{110,230},{79,319},{365,20},{318,67},{280,143},{212,231},{166,319}}},
 {{ {},{},{},{207,72},{336,68},{},{},{},{},{},{}},{{468,109},{376,98},{},{},{},{272,233},{},{148,94}},{{174,4},{146,56},{130,98},{89,185},{55,310},{315,68},{273,104},{236,151},{206,232},{171,314}}},
 {{ {},{},{},{139,106},{317,108},{},{},{},{},{},{}},{{461,126},{365,111},{},{},{},{263,254}},{{134,12},{84,46},{61,108},{42,190},{7,295},{293,104},{217,155},{177,195},{159,277},{147,320}}},
 {{ {},{},{},{75,166},{304,145},{301,23},{395,22},{},{},{},{}},{{452,146},{},{},{},{},{251,269}},{{269,2},{169,19},{92,50},{25,94},{4,128},{285,143},{228,163},{166,218},{128,253},{119,314}},{{459,29},{515,91},{569,129},{431,197},{487,254},{554,316}}},
 {{ {},{},{},{9,226},{293,174},{275,55},{391,50},{346,41}},{{446,162},{},{},{},{},{246,284}},{{246,26},{195,52},{135,72},{73,109},{5,165},{254,176},{178,217},{133,256},{81,317}},{{438,49},{495,91},{558,139},{404,215},{478,303}}},
 {{ {},{},{},{-28,261},{284,203},{256,77},{372,72},{329,78}},{{430,184},{},{},{},{},{229,299}},{{240,59},{207,80},{158,110},{83,148},{5,204},{267,200},{169,247},{81,320}},{{409,66},{463,126},{506,158},{564,204},{370,233},{454,314}}},
 {{ {},{},{},{},{269,230},{240,103},{355,98},{315,100}},{{418,197},{},{},{},{},{215,319}},{{221,80},{191,108},{136,141},{70,185},{4,240},{245,226},{174,272},{116,314}},{{391,94},{436,125},{471,177},{540,247},{343,265},{404,314}}},
 {{ {},{},{},{},{262,254},{225,125},{346,122},{313,117},{318,0},{379,11}},{{395,205},{},{},{439,3},{395,24},{},{},{69,191}},{{220,100},{160,144},{103,187},{15,245},{258,249},{199,283},{157,315}},{{394,138},{438,194},{489,234},{553,312},{321,268},{382,316}}},
 {{ {},{},{},{},{250,280},{201,155},{328,153},{292,151},{299,25},{370,44}},{{386,212},{},{},{431,8},{388,32},{},{},{56,202}},{{197,128},{172,143},{114,188},{32,245},{238,278},{180,319}},{{370,158},{394,186},{440,232},{479,276},{551,317},{322,305}}},
 {{ {},{},{},{},{237,312},{189,193},{307,181},{257,185},{270,52},{348,72}},{{385,217},{},{},{422,13},{380,36},{},{},{43,213}},{{183,159},{144,184},{100,213},{45,245},{10,273},{219,310}},{{358,207},{391,250},{433,313}}},
 {{ {},{},{},{},{230,335},{173,201},{297,197},{245,193},{257,68},{334,82},{282,-5}},{{362,219},{},{},{418,15},{375,39},{},{},{39,219}},{{187,177},{129,211},{62,250},{13,282}},{{347,217},{394,279},{427,321}}}
};
struct Solution{
 State k[n];V left,right,hotel,whiteMast,sig;
 float bend;
 Solution(const fit::Vec&x){
 auto d0=[&](int i){return float(x[i]);};
 left={-9.38f+1.65f*d0(0),1.147f,3.334f+2*d0(1)};
 right={9.5f+1.31f*d0(2),1.147f,-2.43f+2*d0(3)};
 bend=.375f+.256f*d0(4);
 hotel={-24.9f+d0(5)*8,35+7*d0(6),-25.6f+9*d0(7)};
 whiteMast={-14.8f+6*d0(8),24+5*d0(9),-43+11*d0(10)};
 sig=hotel+V{-1.86f,4.28f+d0(11)*2,-2.75f};
 for(int i=0;i<n;i++){
 auto&u=k[i];u=prior[i];int j=base+i*d;
 u.eye=u.eye+V{d0(j)*2.55f,d0(j+1)*1.94f,d0(j+2)*3.25f};
 u.yaw+=d0(j+3)*7.5f;u.pitch+=d0(j+4)*5.54f;u.zoom*=expf(d0(j+5)*.174f);u.roll+=d0(j+6)*4.34f;
 u.turn=u.turn+V{d0(j+7)*8,d0(j+8)*11,d0(j+9)*6};u.height+=d0(j+10)*.61f;}}
};
fit::Errors residual(const fit::Vec&x,bool print=false){
 Solution sol(x);fit::Errors loss;auto&k=sol.k;
 for(int j=0;j<base;j++)loss(x[j]*1.61f);
 T house=Survey::brick.world(),high=Survey::office.world();
 for(int i=0;i<n;i++){
 auto&u=k[i];auto cam=u.view();auto&a=marks[i].actor;auto&m=marks[i].city;
 float f=u.time;
 if(print)cout<<int(f)<<"=";
 auto screen=[&](V w){V p=cam.project(w);return V{p.x*576,p.y*324,p.z};};
 auto anchor=[&](V w,V p,float sigma=7.f){
 if(p.x==0&&p.y==0)return;
 V v=screen(w);
 if(print)cout<<" "<<int(round(v.x))<<","<<int(round(v.y));
 if(sigma<2){loss((v.x-p.x)/sigma);loss((v.y-p.y)/sigma);}else{loss.robust((v.x-p.x)/sigma,2.3f);loss.robust((v.y-p.y)/sigma,2.3f);}};
 T root=tr({0,u.height,0})*ry(1),t=root*ry(u.turn.y)*rx(u.turn.x)*rz(u.turn.z);
 V feet[2]={root.rot(sol.left),root.rot(sol.right)};
 V hip[2],knee[2];for(int which=0;which<2;which++){
 float side=which?1.f:-1.f;V h=hip[which]=root({side*1.87f,-.22f,0});
 knee[which]=HeroRig::hinge(h,feet[which],10.3f,10.45f,root.rot({side*sol.bend,0,1}));
 loss(max(0.f,len(feet[which]-h)-20.719f)/.071f);}
 anchor(feet[0],a.ankle,12);
 anchor(feet[0]+ry(-25).rot({0,-.67f,4.619f}),a.toe,12);
 anchor(knee[0],a.knee,22);
 anchor(root({0,-2.13f,0}),a.crotch,i>=14?38:10);
 anchor(t({-2.f,2.13f,1.93f}),a.hipL,10.f);
 anchor(t({2.f,2.13f,1.93f}),a.hipR,10.f);
 anchor(t({0,2.34f,2.28f}),a.waist,8.5f);
 anchor(t({0,10.759f,3.18f}),a.gem,1.77f);
 anchor(t({4.39f,11.72f,0}),a.shoulder,11);
 anchor(house({9,32.73f,8.92f}),m.brick,i>=8?9.f:5.f);
 anchor(house({-.95f,32.73f,8.92f}),m.signL,7.3f);
 anchor(house({9,11.45f,8.92f}),m.bend,21.4f);
 anchor(high({-4,89,6}),m.tower,5.5f);
 anchor(high({-11.42f,85.2f,3.71f}),m.glint,8.39f);
 anchor(sol.whiteMast,m.white,7.04f);
 anchor(sol.hotel,m.hotel,7.67f);
 anchor(sol.sig,m.red,i>=12?8.37f:10.7f);
 // Approximate apparent contours by tapered muscle sections. For each
 // image sample, require tangency to a curve swept by spheres in 3D.
 for(int side=0;side<2;side++){
 V foot=feet[side],joint=knee[side],thigh=hip[side];
 V endpoint[]={foot, mix(foot,joint,.217f),mix(foot,joint,.577f)-Z*.17f,joint,mix(joint,thigh,.45f),mix(joint,thigh,.71f),thigh};
 constexpr float sizes[]={1.068f,1.1f,1.556f,1.44f,2.048f,2.249f,2.16f};
 for(auto z:(side?marks[i].other:marks[i].contour)){
 V ray=cam.ray(z.x/576,z.y/324);
 float gap=1e7f;
 for(int j=0;j<6;j++){
 V a=endpoint[j]-cam.eye,b=endpoint[j+1]-endpoint[j];
 V aperp=a-ray*dot(a,ray),bperp=b-ray*dot(b,ray);
 float t=sat(-dot(aperp,bperp)/(dot(bperp,bperp)+.00001f));
 float r=mix(sizes[j],sizes[j+1],t),depth=dot(a+b*t,ray);
 if(depth>2)gap=min(gap,(len(aperp+bperp*t)-r)*u.zoom/depth);}
 loss.robust(clamp(gap,-150.f,150.f)/7.8f,1.49);}}
 if(print)cout<<" height "<<u.height<<" fov "<<cam.fov<<endl;
 // Smooth actual velocity and acceleration; permit continuous crane
 // travel while strongly discouraging zoom breathing and ankle slide.
 for(int j=0;j<d;j++){
 int p=base+d*i+j;
 loss(x[p]*(i==n-1?53.:i==n-2?2.84:j>=7?1.09:.87));
 if(i>0){
 auto norm=[&](int k){
 auto&h=sol.k[k];switch(j){
 case 0:return h.eye.x/2.55f;case 1:return h.eye.y/1.94f;case 2:return h.eye.z/3.25f;
 case 3:return h.yaw/7.5f;case 4:return h.pitch/5.54f;case 5:return logf(h.zoom/526)/.174f;
 case 6:return h.roll/4.34f;case 7:return h.turn.x/8;case 8:return h.turn.y/11;case 9:return h.turn.z/6;default:return h.height/.61f;}};
 auto vel=[&](int k){return (norm(k)-norm(k-1))*10/(sol.k[k].time-sol.k[k-1].time);};
 loss(vel(i)*(j==10?7.1:j>=7?2.77:j==5?4.97:1.11));
 if(i>1)loss((vel(i)-vel(i-1))*(j==5?13.63:j>=7?8.8:6.27));}}
 loss(max(0.f,.726f-u.eye.y)/.067f);loss(max(0.f,-.091f-sol.bend)/.131f);
 loss(max(0.f,340-u.zoom)/11);loss(max(0.f,u.zoom-718)/14);
 loss(max(0.f,12.2f-u.eye.z)/1.37f);
 loss(max(0.f,17.83f-u.height)/.32f);loss(max(0.f,u.height-19.94f)/.145f);
 }
 return loss;}
void run(){
 fit::Vec x(base+d*n);
 x=fit::solve(x,[](const fit::Vec&v){return residual(v);},95,.0008,11);
 Solution r(x);residual(x,true);
 ofstream o("work/lift_keys.h");
 o<<fixed<<setprecision(6)<<"#pragma once\n";
 auto value=[&](string name,V p){o<<"constexpr V "<<name<<"=";fit::write(o,p);o<<";\n";};
 value("footL",r.left);value("footR",r.right);value("mast",r.whiteMast);value("hotel",r.hotel);value("sign",r.sig);
 o<<"constexpr float bend="<<r.bend<<"f;\n";
 o<<"constexpr State poses[]={\n";
 for(const auto&u:r.k){
 o<<"{"<<u.time<<"f,";fit::write(o,u.eye);o<<","<<u.yaw<<"f,"<<u.pitch<<"f,"<<u.zoom<<"f,"<<u.roll<<"f,";
 fit::write(o,u.turn);o<<","<<u.height<<"f},\n";}
 o<<"};\n";o.flush();if(!o)throw runtime_error("writing keys");}
}
int main()try{liftFit::run();return 0;}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
