#pragma once
#include "city.h"
#include "hero.h"
#include "beast.h"
#include "throw_motion.h"
#include "tracking.h"
#include "lens.h"
#include "correction.h"
#include "effects.h"
#include "lettering.h"
#include "props.h"
#include "fracture.h"
#include "advert.h"
#include "panorama.h"
struct Battle{
 Batch&b;HeroRig&hero;Beast&kaiju;Camera&cam;LightState&light;District&city;Effects&fx;Lettering&letters;Correction fine;Props&prop;Facade&glass;
 void shake(float f,float a){
 a*=.52f;
 cam.shiftX+=a*(.64f*sinf(.769f*f)+.36f*cosf(1.897f*f));
 cam.shiftY+=a*(.77f*cosf(.531f*f)+.23f*sinf(1.216f*f));
 cam.roll+=a*58*sinf(f*.37f);}
 void canyon(int range=5,float r=36){
 city.street();
 Batch::ActorScope buildings(b,Batch::Actor::building,"street_towers");
 for(int i=-range;i<=range;i++)for(int side:{-1,1}){
 int seed=i*53+side*123;
 float x=side*(r+4+noise(seed+71)*14),z=26.f*i;
 float h=15.f+noise(seed+11)*30;
 city.tower(tr({x,0,z})*ry(-90.f*side),23,h,18,seed,seed%3?Concrete:Glass,abs(i)>2?1:3);}
 city.skyline({},161,31);}
 void panorama(float f){
 AerialSet set{b,city,letters};
 set.lens(cam,f);
 light.sun={-.793f,.52f,-.693f};light.fog=.00387f;light.shadowRadius=118;light.focus={5,22,8};
 light.exposure=1.18f;
 float up=s(1784,1951,f),rise=s(1832,1919,f),raise=s(1863,1942,f);
 HeroRig::Pose p;
 p.center={-13.49f,13.47f+6.54f*up,3.21f};p.yaw=131+26*up;
 p.feet[0]={-6.31f,1,2.77f};p.feet[1]={6.92f,1,-1.23f};
 p.chestRot={33-23*up,-7,3};p.kneeOut=.851f-.42f*up;
 p.grip[0]=mix(V{-7,-8,6},V{-5,-12,4},up);p.grip[1]=mix(V{7,-8,6},V{5,-12,4},up);p.look={-26+14*up,4,0};p.curl[0]=.77f;
 hero.draw(b,p);
 T pose=tr({38+1*rise,-14.89f+19.48f*rise,-15.f})*ry(-63+14*raise)*rx(25.f-27.f*rise-6*raise)*scale(1.11f);
 kaiju.draw(b,pose,.196f+.41f*rise,4*sinf(f*.05f),f,.17f,0,.187f,16*raise);
 city.street();set.skyline();
 set.officeWall();
 fx.dust(f,{34,11,-9},{24,18,17},28,.719f,418);
 fx.dust(f,{44,27,-3},{24,16,15},15,.426f,306);
 fx.dust(f,{-12,10,3},{17,12,17},16,.41f,66);
 shake(f,.002f);
 }
 // A weighted two-vector registration in the moving head's coordinates.
 // Solve image roll and magnification together about the nearer iris.
 void closeLens(float f){
 if(f>=2407)return;
 V o=kaiju.iris;
 V e=path(f,{{2282,{92,50,22}},{2301,{95,67,19}},{2316,{65,58,18}},{2328,{75,79,14}},{2336,{98,95,11}},{2342,{92,87,9}},{2350,{50,56,8}},{2357,{38,53,7.25f}},{2362,{41,41,7.17f}},{2369,{59,17,8.28f}},{2377,{60,-15,10}},{2387,{44,-30,15}},{2407,{23,-26,19}}});
 V top=path(f,{{2282,{75,99}},{2301,{74,128}},{2316,{31,114}},{2328,{55,157}},{2337,{82,201}},{2349,{47,182}},{2356,{-12,159}},{2362,{-18,157}},{2369,{25,129}},{2377,{23,79}},{2387,{27,33}},{2407,{8,18}}});
 V low=path(f,{{2282,{91,125}},{2301,{119,159}},{2316,{85,144}},{2328,{112,204}},{2337,{164,262}},{2349,{201,202}},{2356,{186,184}},{2362,{150,130}},{2369,{128,134}},{2377,{109,87}},{2387,{69,60}},{2407,{32,45}}});
 V axis=path(f,{{2282,{1,.18f,.22f}},{2316,{1,.08f,.24f}},{2341,{1,.33f,.59f}},{2357,{1,-.156f,.719f}},{2368,{1,-.425f,.764f}},{2386,{1,-.38f,.611f}},{2408,{1,-.219f,.127f}}});
 Camera side;
 side.eye=o+unit(kaiju.cranial.rot(axis))*e.z;side.target=o;
 V right=side.right(),up=side.up();
 float sn=0,cs=0,norm=0;
 auto match=[&](V p,V t,float w){
 V d=p-o;
 float z=dot(p-side.eye,side.forward());
 float x=dot(right,d)/z,y=dot(up,d)/z;
 float dx=t.x-e.x,dy=e.y-t.y;
 cs+=w*(dx*x+dy*y);sn+=w*(dx*y-dy*x);norm+=w*(x*x+y*y);};
 match(kaiju.upperLip,top,1);match(kaiju.mandibleTip,low,.72f);
 side.roll=atan2f(sn,cs)/rad;
 side.fov=clamp(2*atanf(70*norm/max(.001f,hypotf(cs,sn)))/rad,24.f,56.f);
 side.shiftX=e.x/250-.5f;side.shiftY=e.y/140-.5f;
 float blend=s(2380,2407,f);
 float roll=side.roll;while(roll-cam.roll>180)roll-=360;while(roll-cam.roll<-180)roll+=360;
 cam.eye=mix(side.eye,cam.eye,blend);cam.target=mix(side.target,cam.target,blend);
 cam.roll=mix(roll,cam.roll,blend);cam.fov=mix(side.fov,cam.fov,blend);
 cam.shiftX=side.shiftX*(1-blend);cam.shiftY=side.shiftY*(1-blend);
 }
 void prowl(float f){
 float pull=s(2390,2562,f);
 float jaw=path(f,{{2282,{.32f}},{2324,{.49f}},{2360,{1}},{2386,{.72f}},{2432,{.24f}},{2510,{.12f}}}).x;
 T body=tr({0,0,0})*ry(-90)*rx(28.f-24*s(2330,2412,f));
 kaiju.draw(b,body,jaw,2+6*sinf(f*.061f),f,.12f,0,.79f);
 V q=kaiju.snout;
 cam.eye=path(f,{{2282,{q.x-4,q.y+7,q.z+17}},{2315,{q.x-2,q.y+3.3f,q.z+15.5f}},{2355,{q.x-3,q.y-2.8f,q.z+14.1f}},{2389,{-14,19,23.9f}},{2417,{-6,24,27}},{2440,{4,32,25}},{2469,{27,31,18}},{2505,{44,24,12}},{2563,{69,10,23}}});
 cam.target=path(f,{{2282,{q.x+3,q.y+1,q.z}},{2320,{q.x+2,q.y+1,q.z}},{2361,{q.x+.51f,q.y-3.4f,q.z}},{2400,{-12,26,2}},{2430,{-4,34,1}},{2450,{5,36,1}},{2487,{10,34,0}},{2510,{7,30,1}},{2562,{3,24,6}}});
 cam.fov=path(f,{{2282,{41}},{2355,{39}},{2380,{51}},{2427,{38}},{2460,{39}},{2514,{44}},{2563,{49}}}).x;
 cam.roll=path(f,{{2282,{-12}},{2342,{-23}},{2377,{15}},{2405,{-9}},{2450,{4}},{2558,{1}}}).x;
 closeLens(f);
 light.sun={.38f,.73f,-.87f};light.exposure=.51f+.48f*pull;light.fog=.0024f;light.focus={-7,23,0};
 city.street();city.skyline({},147,32);city.glassHighrise(tr({-54,0,-56})*ry(26));
 city.tower(tr({-16,0,-39}),24,32,23,7,Glass,2);city.tower(tr({35,0,-19})*ry(55),16,42,15,5,Concrete,2);
 {
 HeroRig::Pose p;p.center={-70,20,44};p.yaw=127;p.grip[0]={-5,-12,3};p.grip[1]={6,-11,4};hero.draw(b,p);}
 fx.dust(f,{8,0,3},{24,17,22},31,.7f,119);
 fx.dust(f,{13,18,2},{15,11,12},14,.28f,192);
 shake(f,.006f+.018f*bell((f-2388)/32));
 }
 void charge(float f){
 HeroRig::Pose p;
 float t=s(2563,2762,f),rush=s(2723,2796,f);
 p.center={-10,19.6f,0};p.yaw=164;
 p.feet[0]={-6.8f,1,2};p.feet[1]={6.8f,1,-2};
 p.grip[0]={-4.456f,-13.31f,4.237f};p.grip[1]={4.418f,-13.32f,4.255f};
 p.chestRot={4+7*rush,-8,1};p.elbowHint[0]={-.87f,-.59f,-.29f};p.elbowHint[1]={.87f,-.59f,-.29f};
 p.curl[0]=.25f+.55f*rush;p.curl[1]=.4f+.43f*rush;
 hero.draw(b,p);
 float stride=sin(f*.25f)*rush;
 float x=9+3.61f*sinf(f*.077f);
 T root=tr({x,1.2f*stride,-107+66*rush})*ry(9.f*sinf(f*.062f)-11*rush)*rx(9+10*rush)*scale(1.07f);
 float open=path(f,{{2563,{.67f}},{2595,{.84f}},{2620,{.79f}},{2633,{1}},{2674,{.25f}},{2701,{.16f}},{2724,{.35f}},{2751,{.89f}},{2776,{.76f}}}).x;
 float swing=path(f,{{2563,{-8}},{2603,{6}},{2645,{21}},{2668,{13}},{2705,{-4}},{2726,{9}},{2776,{-9}}}).x;
 kaiju.draw(b,root,open,swing,f,.12f+.66f*rush,stride*4,.68f,-13.48f+.82f*stride,0,5.384f+3*sinf(f*.118f));
 cam.eye=path(f,{{2563,{1.36f,2.04f,7.25f}},{2640,{.14f,2.05f,9.8f}},{2732,{1.3f,2.32f,13.41f}},{2780,{.54f,2.49f,18}}});
 cam.target=path(f,{{2563,{-3.7f,6.31f,-12}},{2630,{-3.21f,7.42f,-12}},{2730,{-2.22f,7.72f,-16}},{2781,{1.44f,10.75f,-16}}});
 cam.fov=36+6*t+9*rush;light.sun={-.754f,.78f,.138f};light.focus={0,18,-42};light.shadowRadius=91;light.fog=.00191f;
 canyon(5,32);city.tower(tr({18,0,-26})*ry(-16),13,30,15,3,Concrete,3);
 city.tower(tr({-21,0,-48})*ry(26),14,31,19,1,Concrete,3);
 city.rubble({7,0,-42},24,511,82,1.83f);
 fx.dust(f,{6,0,-58+31*rush},{27,8.42f,16},29,.462f);
 fx.dust(f,{5,4,-96+40*rush},{36,11,15},32,.43f,214);
 fx.burst(f,2740,{10,3,-43},{18,2,13},14,218);
 shake(f,.003f+.022f*rush);
 }
 void clash(float f){
 HeroRig::Pose p;
 float block=bell((f-2799)/8.15f),strike=bell((f-2812)/5.38f),land=bell((f-2821)/6.84f);
 float kick=bell((f-2843)/8.56f),lift=s(2861,2879,f);
 p.center=path(f,{{2776,{-9.4f,19.52f,0}},{2787,{-9.3f,19.58f,0}},{2796,{-9.45f,22.63f,1}},{2805,{-7.8f,25.31f,1}},{2813,{-7.12f,21,2}},{2821,{-8,15.71f,2}},{2832,{-7,18.61f,1}},{2842,{-6,20,1}},{2853,{-7.2f,18.41f,1}},{2865,{-6,19.5f,1}},{2879,{-5,20,1}}});
 p.yaw=path(f,{{2776,{164}},{2788,{159}},{2796,{132}},{2806,{148}},{2814,{197}},{2821,{201}},{2831,{169}},{2846,{132}},{2854,{159}},{2866,{177}},{2879,{126}}}).x;
 p.chestRot=path(f,{{2775,{9,-8,1}},{2796,{29,-9,23}},{2805,{35,18,12}},{2812,{31,-9,-31}},{2821,{47,-4,-6}},{2831,{19,-7,4}},{2844,{22,11,4}},{2863,{1,-5,0}},{2879,{1,-29,3}}});
 p.look={-24*land-9*lift,6-28*strike,4};
 p.grip[0]=path(f,{{2776,{-4.456f,-13.31f,4.237f}},{2792,{-9,2,8}},{2803,{-5,-1,14}},{2814,{-4,-2,13}},{2822,{-6,-11,4}},{2833,{-4,-6,11}},{2844,{-1,-10,9}},{2857,{-6,-11,6}},{2868,{-10,-7,4}},{2879,{-2,9,9}}});
 p.grip[1]=path(f,{{2776,{4.418f,-13.32f,4.255f}},{2797,{4,7,11}},{2809,{8,-6,1}},{2818,{5,-9,2}},{2827,{5,-11,4}},{2841,{4,5,12}},{2854,{8,-9,6}},{2866,{4,-8,11}},{2879,{0,12,6}}});
 // A pivot, an elevated roundhouse and a transfer to the opposite support
 // foot. Knee arcs are recomputed by the two-link leg solver at every tick.
 p.feet[0]=path(f,{{2776,{-6.8f,1,2}},{2782,{-6.6f,1,2}},{2788,{-5,7,-4}},{2793,{-8,14,11}},{2803,{-12,24,12}},{2811,{-19,33,3}},{2816,{-12,17,5}},{2824,{-7,1,1}},{2840,{-6,1,3}},{2852,{-7,1,2}},{2879,{-6.8f,1,1}}});
 p.feet[1]=path(f,{{2776,{6.8f,1,-2}},{2789,{6.8f,1,-2}},{2802,{7.12f,5,-3}},{2810,{5,3,2}},{2820,{7,1,4}},{2833,{8,1,-3}},{2841,{4,14,-15}},{2846,{5,13,-12}},{2854,{7,1,-5}},{2879,{8,1,-4}}});
 p.curl[0]=p.curl[1]=.73f-.368f*lift;
 hero.draw(b,p);
 float jaw=.718f+.16f*cosf(.182f*f),turn=9*sinf(f*.173f);
 V center=path(f,{{2776,{7,0,-58}},{2788,{4,0,-41}},{2797,{1,0,-31}},{2805,{-.91f,2,-28}},{2816,{-4,1,-34}},{2825,{-1,1,-31}},{2838,{3,1,-28}},{2847,{8,2,-26}},{2859,{6,2,-32}},{2871,{6,2,-29}},{2879,{11,2,-21}}});
 float yaw=path(f,{{2776,{2}},{2794,{-6}},{2803,{-27}},{2815,{-46}},{2820,{-18}},{2837,{-10}},{2845,{23}},{2858,{-13}},{2868,{-31}},{2879,{-51}}}).x;
 float pitch=path(f,{{2776,{21}},{2798,{-1}},{2811,{5}},{2820,{29}},{2837,{17}},{2846,{11}},{2863,{3}},{2879,{2}}}).x;
 T root=tr(center)*ry(yaw)*rx(pitch);
 T spine=Beast::spinePose(root,f,turn);
 T neck=Beast::neckPose(spine,f,turn,0,jaw,9*lift,5);
 T skull=Beast::skullPose(neck,jaw);
 V cheek=skull({-4.33f,1.4f,6.51f});
 V delta=hero.soles[0]-cheek;
 root.o=root.o+delta*min(.89f,15.f/max(1.f,len(delta)))*strike;
 kaiju.draw(b,root,jaw,turn,f,.36f+.39f*block+.27f*kick+.217f*lift,1.143f*sinf(f*.22f),.737f,9*lift,0,5);
 cam.eye=path(f,{{2776,{.3f,2.58f,11.32f}},{2787,{-4.4f,2.82f,9.93f}},{2796,{-10,5,19.3f}},{2807,{-11,9,25}},{2815,{-9,10,29}},{2823,{-6,9,32}},{2830,{-3,7,26}},{2841,{-4,9,18}},{2855,{-5,11,20}},{2865,{-3,15,26}},{2879,{2,21,15}}});
 cam.target=path(f,{{2776,{-.48f,7.1f,-14}},{2785,{-1,7.4f,-14}},{2793,{-4.18f,14,-17}},{2805,{-4,26.32f,-7}},{2812,{-6,26,-3}},{2824,{-2,23,-5}},{2833,{-1,23,-9}},{2843,{-.28f,21,-4}},{2852,{-.51f,23.61f,-9}},{2863,{-3,28,-7}},{2879,{0,32,-7}}});
 cam.fov=path(f,{{2776,{46}},{2791,{51}},{2803,{54}},{2814,{61}},{2825,{54}},{2845,{53}},{2863,{51}},{2879,{49}}}).x;
 cam.roll=4*sinf(f*.23f)+4*block;light.sun={-.739f,.827f,-.57f};
 light.focus={-6,18,-7};light.exposure=1.321f;
 city.street();city.skyline({0,-39,0},198,36);
 city.tower(tr({-42,0,-47})*ry(41),17,27,17,7,Concrete,2);
 T round=tr({39,0,-38});
 b.put(b.block,round*tr(Y*14.1f)*sc({12.62f,14.1f,12.21f}),Wall);
 for(int j=0;j<10;j++)b.put(b.block,round*tr(Y*(1.352f+j*2.79f))*sc({12.821f,.112f,12.54f}),Metal);
 b.put(b.block,round*tr(Y*27.87f)*sc({12.875f,1.285f,12.481f}),SignPaint,{.88f,.793f,.706f});
 letters.print(round*tr(Y*27.85f)*ry(-21)*tr(Z*12.65f),"COLLEGE",8.749f,.984f,SignPaint,{.04f,.04f,.051f});
 city.tower(tr({28,0,-41})*ry(8),8,19,8,7,Concrete,3);
 city.rubble({9,0,-19},21,417,12);
 fx.dust(f,{9,2,-26},{25,10,14},25,.512f);
 fx.dust(f,{18,12,-31},{18,18,11},23,.818f*land+.364f*kick,44);
 for(int j:{2783,2799,2824,2844})fx.burst(f,float(j),{3,11,-14},{21,6,4},19,193,false,.416f);
 shake(f,.007f+.021f*block+.016f*land);
 }
 void lock(float f){
 float flow=s(2945,2987,f);
 float surge=bell((f-2951)/11.f)*.59f+bell((f-2978)/7.f)+bell((f-3069)/14.f);
 float reach=s(2879,2906,f);
 V hold=path(f,{{2879,{6,38,2}},{2902,{10,43,0}},{2936,{9,43,0}},{2967,{8,44,2}},{2985,{7,41,2}},{3013,{8,44,-1}},{3033,{9,43,0}},{3067,{7,40,1}},{3087,{7,38,2}}});
 hold=hold+V{1.39f*fine[8],1.52f*fine[9],1.35f*fine[10]};
 T base=ry(-90+6*sinf(.077f*f)+fine[14]*13)*rx(14+6*sinf(.134f*f)+12*fine[13]+21*s(2958,2984,f)*s(3063,3040,f));
 float jaw=sat(.36f+.163f*sinf(.101f*f)-.19f*bell((f-2951)/9.f)+.27f*fine[17]);
 kaiju.draw(b,base,jaw,0,f,.35f,0,.7f);
 V shift=hold-kaiju.grip;
 b.reset();
 kaiju.draw(b,tr(shift)*base,jaw,0,f,.35f,0,.7f);
 HeroRig::Pose p;p.yaw=83;
 p.center={0,20.47f+.75f*sinf(f*.111f),0};
 p.chestRot={6-9*flow+3*sinf(f*.14f),-8,2};p.look={-14+20*surge,-3-32*flow,7*sinf(.2f*f)};
 p.look.x+=fine[11]*11+2*flow+12*bell((f-2978)/12);
 p.look.y+=fine[12]*12;
 p.open=.069f+.67f*bell((f-2966)/15)+.21f*bell((f-3065)/10);
 T torso=tr(p.center)*ry(p.yaw)*ry(p.chestRot.y)*rx(p.chestRot.x)*rz(p.chestRot.z);
 for(int j=0;j<2;j++){
 float side=j?1.f:-1.f;
 V a={side*4.39f,11.72f,0};
 V h=hold+V{-.21f+.56f*side,-1.98f,-side*1.958f};
 p.elbowHint[j]={side*.75f,-.65f,.91f};
 p.grip[j]=mix(V{side*1.87f,6,10},torso.unrot(h-torso(a)),reach);
 p.curl[j]=.14f+.26f*reach;p.overridePalm[j]=true;
 p.palms[j]=ry(j?-4:189)*rz(j?-9:1)*rx(-5);
 }
 hero.measure(p);
 cam.eye=path(f,{{2879,{2,33,13}},{2892,{12,37,21}},{2918,{8,35,22}},{2945,{10,36,20}},{2966,{11,35,15}},{2987,{13,37,9}},{3016,{13,35,10}},{3041,{14,37,9}},{3066,{12,39,10}},{3087,{14,39,9}}});
 cam.target=path(f,{{2879,{5,40,1}},{2890,{17,38,0}},{2914,{11,38,0}},{2945,{12,38,1}},{2968,{9,39,1}},{2988,{7,39,0}},{3015,{8,39,0}},{3045,{6,39,-1}},{3086,{7,39,-2}}});
 cam.fov=path(f,{{2880,{43}},{2915,{36}},{2953,{34}},{2983,{32}},{3035,{29}},{3086,{38}}}).x;
 cam.roll=3*sinf(f*.189f);
 Marks marks(f);
 float over=s(2958,3008,f);
 cam.eye.y-=3.7f*(1-over);
 LensSolver::horn(cam,f,hero.eyePoint,hold,kaiju.snout-Y*2.16f,kaiju.tip,marks);
 V leftElbow=path(f,{{2892,{.25f,.9f}},{2928,{.445f,.8f}},{2954,{.306f,.818f}},{2987,{.53f,1.21f}},{3011,{.52f,1.23f}},{3042,{.49f,1.12f}},{3074,{.481f,1.075f}}});
 V rightElbow=path(f,{{2892,{.4f,.9f}},{2928,{.415f,.8f}},{2954,{.564f,.89f}},{2987,{.716f,1.03f}},{3011,{.866f,1.17f}},{3041,{.961f,1.06f}},{3074,{.879f,1.21f}}});
 hero.aimElbow(p,cam,0,leftElbow,.91f);hero.aimElbow(p,cam,1,rightElbow,.96f);
 for(int j=0;j<2;j++){
 V axis=unit(p.grip[j]),hint=unit(p.elbowHint[j]-axis*dot(p.elbowHint[j],axis));
 float ang=fine[15+j]*.65f;
 V goal=hint*cosf(ang)+cross(axis,hint)*sinf(ang);
 V outward={j?1.f:-1.f,-.52f,.774f};
 p.elbowHint[j]=unit(mix(goal,outward,.548f));}
 hero.draw(b,p);
 light.lamp=hold;light.energy=1.21f*surge;light.sun={-.83f,.59f,-.38f};light.focus=hold;light.shadowRadius=32;
 light.exposure=.76f;light.fog=.004f;
 city.skyline({0,-118+88*s(3001,3058,f),0},189,42);city.tower(tr({-38,-19,-41})*ry(36),30,55,21,3,Glass,2);
 city.tower(tr({-68,-28,13})*ry(-32),22,62,17,3,Glass,1);
 fx.arc(f,hold,kaiju.origin,surge);fx.arc(f,hold,kaiju.tip,surge);
 fx.dust(f,hold-Y*2.13f,{3,3,2},15,.31f*(.36f*surge+bell((f-2990)/7)),789,{.68f,.79f,.76f});
 shake(f,.005f+.011f*surge);
 }
 void crash(float f){
 float t=s(3086,3112,f),crush=s(3108,3126,f);
 HeroRig::Pose p;
 p.center=path(f,{{3086,{.06f,20,34.3f}},{3092,{-1,20.2f,27.8f}},{3101,{-1,22.13f,9.12f}},{3109,{.25f,20.28f,.01f}},{3116,{.4f,19.27f,-1.73f}},{3124,{0,18.41f,-.39f}},{3147,{.38f,17.97f,-.9f}},{3177,{.48f,17.45f,-1.62f}}});
 p.yaw=-5+11*(1-t);
 p.chestRot=path(f,{{3086,{-8,6,0}},{3095,{2,1,-3}},{3103,{13,-1,4}},{3110,{16,8,-3}},{3118,{1,14,3}},{3124,{1,12,5}},{3135,{6,3,2}},{3153,{-7,11,4}},{3177,{1,5,3}}});
 p.look=path(f,{{3086,{1,23,8}},{3093,{21,12,2}},{3103,{22,4,-2}},{3110,{6,5,5}},{3120,{8,4,2}},{3130,{16,8,11}},{3141,{24,14,-2}},{3154,{12,24,4}},{3177,{25,7,9}}});
 p.open=.573f*(1-crush)+.18f;
 p.grip[0]=path(f,{{3086,{-4,6,9}},{3093,{-10.6f,8,3}},{3103,{-13,6,1}},{3111,{-14,-1,2}},{3118,{-10.46f,-1.785f,6.52f}},{3127,{-10.96f,-1.994f,6.73f}},{3177,{-11.14f,-4.233f,5.8f}}});
 p.grip[1]=path(f,{{3086,{6,6,8}},{3093,{10.4f,7.64f,3.1f}},{3103,{12,7,3.61f}},{3111,{14.31f,1,0}},{3122,{12.43f,-1.68f,5.83f}},{3142,{12,-4.41f,5}},{3177,{12,-7.24f,6}}});
 p.elbowHint[0]={-.834f,1.34f,-.36f};p.elbowHint[1]={.75f,1.18f,-.357f};
 p.feet[0]={-7.5f,4+3*crush,5};p.feet[1]=mix(V{19,13,9},V{8,4,11},s(3120,3146,f));
 for(auto&a:p.feet)a.z+=p.center.z;
 p.curl[0]=p.curl[1]=.116f+.16f*crush;
 p.overridePalm[0]=p.overridePalm[1]=true;
 p.palms[0]=rz(109+70*s(3098,3118,f))*ry(-14)*scale(1.19f);
 p.palms[1]=rz(-89-62*s(3104,3143,f))*ry(45);
 hero.draw(b,p);
 // Follow the flight and open the lens at the instant of impact.
 V lens=path(f,{{3086,{2.14f,38.5f,42.23f}},{3089,{-.8f,38.6f,44.2f}},{3094,{-1.54f,37.17f,47.49f}},{3099,{-1.83f,34.96f,51.97f}},{3104,{-2.53f,34.2f,54.86f}},{3110,{-3.89f,33.3f,53.6f}},{3127,{-4.3f,32.67f,55.93f}},{3177,{-4.73f,33.36f,61.28f}}});
 cam.eye=lens;cam.target=mix(hero.eyePoint,V{.5f,27,-1},s(3087,3101,f));
 cam.roll=path(f,{{3086,{-2}},{3093,{2}},{3103,{5}},{3111,{-4}},{3131,{-1}},{3177,{1}}}).x;
 cam.fov=path(f,{{3086,{34}},{3091,{38}},{3094,{40}},{3100,{43.7f}},{3105,{45.3f}},{3112,{32.7f}},{3121,{29.1f}},{3135,{30.84f}},{3155,{34.9f}},{3177,{31.5f}}}).x;
 V aim=path(f,{{3086,{.412f,.34f}},{3087,{.408f,.324f}},{3090,{.314f,.271f}},{3093,{.299f,.23f}},{3096,{.285f,.287f}},{3099,{.271f,.358f}},{3104,{.344f,.274f}},{3110,{.425f,.201f}},{3122,{.413f,.21f}},{3176,{.411f,.172f}}});
 cam.align(hero.eyePoint,aim.x,aim.y);
 light.sun={.792f,.591f,.573f};light.focus={0,29,-3};light.shadowRadius=45;
 city.street();city.skyline({0,0,-49},218,58);
 for(int j=0;j<73;j++){V a={-104+float(j%13)*18,0,-43-19.f*float(j/13)};city.tower(tr(a)*ry(17),15,18+noise(j*7)*34,15,j*3,j%3?Concrete:Glass,1);}
 city.tower(tr({-38,0,-19}),18,37,17,4,Glass,2);city.tower(tr({-59,0,-5}),24,27,25,2,Concrete,2);
 T wall=tr({-4.07f,0,-4.356f});
 for(int i:{-1,1})b.cube(wall,{i*17.984f,34.21f,.046f},{.515f,68.42f,.58f},Alloy,{.415f,.476f,.47f});
 for(float y:{14.6f,41.3f,42.8f,56.9f})b.cube(wall,{0,y,-.227f},{36.32f,.438f,1.68f},Alloy,{.512f,.596f,.559f});
 b.cube(wall,{0,34,-11.41f},{35.74f,68.15f,16.9f},Plain,{.008f,.014f,.017f});
 for(int j=0;j<22;j++){
 float t=3.09f*j;
 b.cube(wall,{0,t,-1.83f},{35.81f,.24f,2.08f},Plain,{.092f,.122f,.118f});}
 for(int side:{-1,1})b.cube(wall,{18.26f*side,33,-1.371f},{.84f,67,2.64f},Metal);
 glass.draw(f,wall);
 T bill=tr({31.46f,0,-17})*ry(-7);
 city.tower(bill,13,27.1f,12,7,Concrete,2);
 rooftopSign(b,letters,bill*tr({0,33.017f,6.67f})*scale(.768f));
 city.tower(tr({23.3f,0,-32})*ry(10),11.6f,35,16,1,Concrete,1);
 city.tower(tr({45,0,-17})*ry(-17),12,46,18,7,Concrete,2);
 city.tower(tr({37,0,-46})*ry(18),17,47,18,4,Glass,2);
 craneLattice(b,tr({-10.4f,0,7})*rz(17)*ry(-5));
 fx.burst(f,3108,{0,28,-2},{14,9,1},13.96f,797,true);
 fx.burst(f,3111,{0,37,-4},{14,12,2},11,447);
 fx.dust(f,{0,22,-2},{15,15,3},16,.281f*crush,521,{.063f,.068f,.064f});
 for(int i:{-1,1})fx.dust(f,{i*11.f,13,2},{4.25f,12,6},16,.513f*crush,1083+i*73,{.136f,.137f,.143f});
 fx.dust(f,{0,38,-.5f},{13,5,4},16,.621f*crush,515,{.148f,.151f,.153f});
 float flash=bell((f-3087.36f)/2.329f);light.lamp=hero.eyePoint+V{1.14f,.236f,3.33f};light.energy=flash;
 if(f<3095){
 fx.puff(light.lamp,3.43f,2.78f,.866f*flash,.328f,{.561f,1.27f,1.019f},1);
 fx.arc(f,light.lamp,hero.wrists[1],flash*.39f);fx.arc(f,hero.wrists[0],light.lamp,flash*.45f);
 fx.dust(f,light.lamp,{5,2,1},27,flash*.827f,1283,{.573f,.982f,.827f});}
 shake(f,.0024f+.015f*bell((f-3113)/10.f));
 }
 void throwDown(float f){
 float hoist=s(3341,3395,f),throwing=s(3386,3438,f),impact=s(3431,3451,f);
 float swing=bell((f-3289)/14.f);
 V pivot=path(f,{{3249,{5,22,-8}},{3294,{8,23,-8}},{3341,{6,22,-8}},{3357,{-.6f,20,-10}},{3379,{-2,20,-9}},{3390,{-3,21,-9}},{3405,{-6,32,-2}},{3419,{-8,32,11}},{3436,{-7,27,30}},{3451,{-6,19,49}},{3462,{-3,16,61}}});
 pivot.y+=5.9f*s(3351,3341,f)+1.07f*s(3300,3320,f)*s(3351,3340,f);
 float pitch=path(f,{{3249,{4}},{3300,{12}},{3345,{4}},{3361,{-7}},{3383,{-13}},{3390,{-9}},{3396,{28}},{3404,{80}},{3414,{100}},{3424,{113}},{3434,{137}},{3445,{159}},{3458,{185}},{3474,{221}}}).x;
 float turn=path(f,{{3249,{-73}},{3272,{-68}},{3293,{-61}},{3333,{-61}},{3341,{-62}},{3361,{-13}},{3382,{-8}},{3394,{-31}},{3404,{-33}},{3412,{-19}},{3422,{-17}},{3439,{-26}},{3450,{-42}},{3467,{-4}}}).x;
 float bank=path(f,{{3341,{0}},{3364,{4}},{3388,{14}},{3406,{-26}},{3426,{7}},{3449,{13}}}).x+8*swing;
 float spin=s(3390,3404,f)*s(3459,3446,f);
 pivot.y-=2.36f*spin;
 T base=tr(pivot)*rz(22.f*spin)*ry(turn)*rx(pitch)*rz(bank)*tr({0,-22,0});
 float lift=s(3336,3360,f)*s(3402,3382,f);
 V attack=path(f,{{3249,{-5,7,.58f}},{3259,{-4,6,.68f}},{3264,{13,3,.74f}},{3272,{52,13,.906f}},{3278,{44,16,.6f}},{3285,{23,14,.22f}},{3290,{26,18,.24f}},{3300,{42,34,.18f}},{3307,{56,26,.16f}},{3312,{65,22,.22f}},{3319,{27,14,.48f}},{3327,{-1,4,.81f}},{3337,{-7,8,.61f}},{3351,{0,0,.86f}}});
 float jaw=mix(attack.z,.72f+.23f*cosf(f*.131f),s(3340,3351,f));
 // Solve against the original grip targets. Moving those with the creature
 // would feed the contact correction back into the hero's arm IK.
 float strike=.147f-.096f*swing+.287f*s(3335,3351,f)+.081f*lift;
 T guide=Beast::spinePose(base,f,1.6f*swing);
 auto contact=throwMotion::sample(f);
 base.o=base.o+contact.offset;
 kaiju.draw(b,base,jaw,1.6f*swing,f,strike,0,.418f+.556f*throwing,31*lift,attack.x,attack.y+contact.joints.nod,&contact.joints);
 HeroRig::Pose p;
 p.center=path(f,{{3250,{-11,12,6.5f}},{3312,{-10,12.5f,4.7f}},{3327,{-11,14.2f,12.2f}},{3336,{-9,14.1f,13.3f}},{3343,{-7,15.8f,13.3f}},{3354,{-3.7f,17,5.2f}},{3367,{.4f,18.1f,6}},{3379,{1.6f,17.7f,6}},{3390,{8.2f,15.8f,5}},{3401,{9.3f,16.7f,1.8f}},{3423,{8,19,0}},{3440,{8,18,1}}});
 p.yaw=path(f,{{3314,{110}},{3335,{148}},{3347,{163}},{3359,{166}},{3373,{197}},{3382,{244}},{3389,{304}},{3406,{350}},{3432,{374}}}).x;
 p.chestRot=path(f,{{3291,{54,-6,-9}},{3311,{56,-9,-9}},{3325,{47,-11,-13}},{3340,{48,-17,-11}},{3348,{47,-19,-10}},{3363,{16,-8,-6}},{3384,{21,-15,11}},{3396,{35,27,12}},{3405,{9,35,-8}},{3420,{11,21,-12}}});
 p.look={-14-11*lift,5+17*lift,7};
 p.kneeOut=.893f;
 // Compress the left hip fold as the torso pitches over the planted leg.
 p.hipFold[0]=.28f*s(51,56,p.chestRot.x);
 p.grip[0]=mix(V{-7,3,11},V{-7,9,8},hoist);p.grip[1]=mix(V{4,6,12},V{6,10,5},hoist);
 p.grip[0]=mix(p.grip[0],V{-11,-6,6},throwing);p.grip[1]=mix(p.grip[1],V{11,-7,2},throwing);
 p.feet[0]=path(f,{{3320,{-7,1,6}},{3344,{-6,2,5}},{3359,{-15,13,-11}},{3371,{-13,6,-7}},{3382,{-9,1,-4}},{3401,{-7,1,3}}});
 p.feet[1]=path(f,{{3318,{9,1,-6}},{3338,{7,2,-1}},{3344,{10,9,-10}},{3350,{5.8f,13,-15.51f}},{3358,{8,5,7}},{3376,{6,1.2f,7}},{3390,{9,1,-6}},{3408,{9,1,-5}}});
 // The ankle is one unit above the planted sole. Ease the spline into
 // ground contact before solving the knee, including between keys.
 for(auto&foot:p.feet){
  float a=max(0.f,foot.y-1.f),t=sat(a/.075f);
  foot.y=1.f+a*t*(2-t);
 }
 p.curl[0]=p.curl[1]=.72f-.56f*s(3395,3416,f);
 T t=hero.place(p);
 for(int j=0;j<2;j++){
 V shoulder{j?4.39f:-4.39f,11.72f,0};
 float side=j?1.f:-1.f;
 T anchor=Beast::shoulderPose(guide,side,strike,f);
 V w=t(shoulder),bone=Beast::elbowPose(anchor,side,strike)({0,0,5.78f});
 V target=bone+unit(w-bone)*3.91f;
 V hold=t.unrot(target-w);
 auto limit=[](float v,float lo){float d=v-lo;return lo+.5f*(d+sqrtf(d*d+1.21f));};
 hold.x=side*limit(side*hold.x,-.97f);
 hold.z=limit(hold.z,7.62f);
 hold.y=limit(hold.y,-6.28f);
 float grip=s(3323,3342,f)*s(3407,3390,f);
 p.grip[j]=mix(p.grip[j],hold,grip);
 p.elbowHint[j]=mix(p.elbowHint[j],V{j?1.19f:-1.19f,-.52f,.49f},grip);}
 // Leave room inside the right elbow as the grip releases.
 V& right=p.grip[1];
 right=right+unit(right)*(.33f*s(7.5f,6.8f,len(right)));
 hero.draw(b,p);
 if(f<3351){
 // Orbit about the occiput. Distances stay well clear of the beak, even while it swings past the lens.
 V pose=path(f,{{3249,{14,16,36.2f}},{3260,{12,15,35.2f}},{3266,{4,11,32.2f}},{3273,{-18,11,31.3f}},{3283,{-8,13,26.3f}},{3293,{-7,15,25.6f}},{3302,{-13,19,31.2f}},{3313,{-11,20,34.2f}},{3323,{-4,21,38.1f}},{3333,{-2,34,43.6f}},{3343,{2,33,48.5f}},{3351,{0,33,52.5f}}});
 V layout=path(f,{{3249,{91,49,38}},{3259,{91,52,38}},{3265,{109,46,38}},{3273,{163,50,38}},{3279,{187,63,36}},{3286,{175,99,34}},{3294,{157,94,33}},{3305,{142,48,36}},{3314,{151,42,37}},{3323,{136,47,38}},{3332,{127,61,39}},{3343,{137,52,43}},{3351,{153,47,47}}});
 cam.target=kaiju.headBase;cam.eye=cam.target+(ry(pose.x)*rx(pose.y)).rot(Z)*pose.z;
 cam.fov=layout.z;cam.shiftX=layout.x/320-.5f;cam.shiftY=layout.y/180-.5f;
 cam.roll=1.9f*sinf(f*.24f)-4*swing;
 }
 else{
 cam.eye=path(f,{{3351,{-18,4,25}},{3368,{-9,5,36}},{3388,{6,4,43}},{3404,{9,2,63}},{3418,{8,2,71}},{3440,{3,1.9f,73}},{3466,{3,2.2f,81}}});
 cam.target=path(f,{{3351,{-6,26,1}},{3372,{-1,24,0}},{3394,{0,23,3}},{3405,{1,29,-1}},{3419,{0,29,11}},{3440,{1,20,26}},{3465,{0,14,43}}});
 cam.fov=59-6*throwing;cam.roll=2+6*sinf(f*.112f)+6*s(3390,3410,f);}
 light.sun={.72f,.72f,.31f};light.shadowRadius=69;light.focus=pivot;light.exposure=.93f-.69f*impact;
 if(f>=3351)light.sun=mix(light.sun,{.536f,.827f,-.954f},s(3370,3391,f));
 light.fade=1-.835f*s(3448,3469,f)-.165f*s(3481,3502,f);
 if(f<3351){
 city.street();
 Batch::ActorScope buildings(b,Batch::Actor::building,"background");
 city.skyline({0,-29,-45},171,38);
 city.glassHighrise(tr({16,0,-101})*ry(-15)*sc({1,.755f,1}));
 city.tower(tr({-57,-11,-38})*ry(21),21,41,14,4,Concrete,3);
 fx.dust(f,{-23,14,0},{19,13,12},24,.38f+.21f*s(3311,3327,f),41,{.192f,.228f,.306f});
 light.sun={.465f,.81f,.117f}; light.exposure=1.074f-.301f*swing;light.fog=.0064f;
 }else canyon(4,54);
 if(f>=3351){
 {Batch::ActorScope traffic(b,Batch::Actor::street,"cars");
 prop.car(tr({5,0,38})*ry(124),5);prop.car(tr({-12,0,42})*ry(173),2);
 prop.car(tr({3,0,59})*ry(-8),5);
 traffic.part("signal");
 prop.pole(tr({7.1f,0,39})*ry(28)*rz(-60*s(3425,3443,f))*scale(1.437f));}
 // Static setbacks clear the mantle during the turn and the landing.
 Batch::ActorScope buildings(b,Batch::Actor::building,"west_facade");
 b.put(b.block,tr({-54,27,8})*sc({12,27,15}),Wall);
 buildings.part("east_towers");
 city.tower(tr({32,0,24})*ry(-64),21,46,11,3,Concrete,3);
 city.tower(tr({39,0,47})*ry(-81),19,47,13,6,Concrete,2);
 fx.dust(f,{-6,1,8},{29,11,19},23,.36f,88,{.185f,.16f,.137f});}
 if(f>=3351){
 Batch::ActorScope buildings(b,Batch::Actor::building,"background");
 city.glassHighrise(tr({-51,0,-61})*ry(-24));}
 if(f>=3351){
 {Batch::ActorScope rubble(b,Batch::Actor::street,"rubble");
 city.rubble({-2,0,23},22,461,62,1,throwMotion::clearLanding);}
 fx.burst(f,3432,{0,3,34},{17,3,12},22,750,false,.71f);
 fx.dust(f,{0,1,32},{23,14+9*impact,14},41,.38f+impact,139,{.048f,.055f,.065f});
 if(f>3430)fx.dust(f,{1,2,47},{20,14,7},27,impact,23,{.035f,.036f,.04f});}
 shake(f,.006f+.03f*swing+.052f*bell((f-3441)/11));
 }
 void run(float f){
 if(f<1950)panorama(f);
 else if(f<2563)prowl(f);
 else if(f<2776)charge(f);
 else if(f<2879)clash(f);
 else if(f<3086)lock(f);
 else if(f<3177)crash(f);
 else throwDown(f);
 }
};
