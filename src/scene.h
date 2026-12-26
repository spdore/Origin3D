#pragma once
#include "hero.h"
#include "beast.h"
#include "tracking.h"
#include "timeline.h"
#include "city.h"
#include "lettering.h"
#include "effects.h"
#include "battle.h"
#include "streets.h"
#include "pulse.h"
#include "crane.h"
#include "lift.h"
struct Scene{
 Batch b;HeroRig hero{b};Beast monster{b};Camera cam;LightState light;
 District city{b};Lettering letters{b};Effects fx{b};Props prop{b};Crowd people{b};Facade glass{b};
 void reveal(float f,Correction fine){
 HeroRig::Pose p;
 p.center=path(f,{{1950,{0,19.6f,0}},{2030,{0,19.6f,0}},{2100,{0,19.65f,0}},{2180,{0,19.45f,0}},{2210,{0,19.12f,0}}});
 p.feet[0]=Lift::footL;p.feet[1]=Lift::footR;p.kneeOut=Lift::bend;p.feet[0].y=p.feet[1].y=1;
 p.yaw=1;p.chestRot=path(f,{{1950,{7,-18,-4}},{2070,{6,-12,-4}},{2120,{6,4,-7}},{2160,{3,5,-12}},{2210,{1,6,-11}}});
 p.seat=V{.704f,-.487f,-.085f}*s(2070,2154,f);
 p.look=path(f,{{2050,{8,3,1}},{2125,{7,14,-6}},{2160,{10.1f,30,4.3f}},{2210,{7.7f,30,3}}});
 p.grip[0]=path(f,{{2043,{-10,-3,6}},{2070,{-7,-4,11}},{2100,{-4,-1,13.3f}},{2130,{-1,-1,13.5f}},{2155,{-1,-2.3f,13.53f}},{2210,{-1,-4,13.2f}}});
 p.grip[1]=path(f,{{2055,{10,-8,-3}},{2082,{10,-9,-1}},{2125,{14,-1,3}},{2160,{12,-4,3}},{2210,{8,-11,3}}});
 p.reach=s(2094,2126,f);p.open=.118f*s(2100,2144,f);
 p.curl[0]=.84f-.87f*s(2094,2135,f)+.52f*s(2144,2210,f);
 p.curl[1]=.68f;
 Survey::pose(f,p.chestRot,p.look,p.seat);
 if(Lift::solveShot(f)){auto k=Lift::state(f);p.center.y=mix(p.center.y,k.height,Lift::weight(f));p.chestRot=mix(p.chestRot,k.turn,Lift::weight(f));}
 hero.measure(p);
 cam.eye=path(f,{{1950,{-6.05f,1.41f,18.8f}},{1985,{-6.85f,1.55f,18.43f}},{2012,{-5.7f,1.82f,16.14f}},{2042,{-1.5f,3.41f,14.f}},{2080,{2.1f,8.65f,17}},{2115,{4.4f,15.3f,21}},{2168,{5.12f,21,25}},{2210,{5.31f,21,25.53f}}});
 cam.target=path(f,{{1950,{-9.1f,2.96f,4.21f}},{1975,{-8.31f,4.78f,4.1f}},{2010,{-3.75f,10.21f,2}},{2042,{-.64f,17.57f,.3f}},{2070,{-.25f,19,.2f}},{2095,{.54f,23.9f,1}},{2130,{3.4f,29.75f,1}},{2175,{6.2f,32.6f,1}},{2210,{5.56f,32.67f,1}}});
 auto lens=path(f,{{1950,{31,11}},{1990,{35,7}},{2040,{38,4}},{2080,{39,1}},{2120,{36,3}},{2170,{31,3}},{2210,{32,2}}});
 cam.fov=lens.x;cam.roll=lens.y;
 Marks(f).fit(cam,hero.eyePoint,hero.gemPoint,f);
 if(f>=2071)Survey::rig(f,hero.gemPoint,cam);
 Lift::setCamera(f,cam);
 if(f>=2035){
 T torso=ry(p.yaw)*ry(p.chestRot.y)*rx(p.chestRot.x)*rz(p.chestRot.z);
 V left=path(f,{{2035,{-.4f,-.25f,13}},{2052,{.069f,-.064f,13.7f}},{2065,{.069f,.074f,13.8f}},{2082,{.055f,.157f,13.88f}},{2104,{-.024f,.162f,13.51f}},{2118,{.022f,.255f,13.23f}},{2130,{.061f,.479f,13.42f}},{2147,{.106f,.556f,13.71f}},{2167,{.074f,.768f,13.61f}},{2210,{.107f,.826f,13.54f}}});
 V right=path(f,{{2035,{1.19f,-.32f,13.9f}},{2070,{1.09f,.57f,14.7f}},{2105,{1.06f,.788f,14.77f}},{2134,{1.137f,.565f,14.63f}},{2170,{.94f,1.14f,14.7f}},{2210,{.786f,1.34f,14.65f}}});
 Camera view=cam; LightState temp=light;fine.lens(view,temp);
 if(f>=2081){
 Marks survey(f);
 if(survey.gem.x>0){
 V v=view.project(hero.gemPoint);
 float a=s(2081,2090,f);
 float dx=a*(survey.gem.x-v.x),dy=a*(survey.gem.y-v.y);
 cam.shiftX+=dx;cam.shiftY+=dy;view.shiftX+=dx;view.shiftY+=dy;}
 if(f>=2116&&survey.eye.x>0){
 V h=view.project(hero.eyePoint);float q=s(2116,2131,f)*.79f;
 V p1=view.ray(survey.eye.x,survey.eye.y);
 V onscreen=view.eye+p1*(h.z/dot(p1,view.forward()));
 V delta=torso.unrot(onscreen-hero.eyePoint);
 p.seat=p.seat+delta*(q*min(1.f,.46f/max(.001f,len(delta))));
 hero.measure(p);}}

 p.guide={view,f};
 V mark=path(f,{{2071,{.047f,.163f,13.91f}},{2081,{.041f,.175f,13.91f}},{2090,{.004f,.192f,14.11f}},{2118,{.03f,.337f,14.27f}},{2131,{.059f,.482f,14.319f}},{2147,{.046f,.64f,14.424f}},{2158,{.027f,.731f,14.288f}},{2175,{.035f,.802f,14.191f}},{2190,{.064f,.797f,14.233f}},{2210,{.099f,.782f,14.32f}}});
 mark.z-=1.439f*s(2118,2142,f);
 left=mix(left,mark,s(2071,2100,f));
 for(int j=0;j<2;j++){
 V w=(j?cam:view).solveWrist(hero.shoulder[j],j?right:left);
 p.grip[j]=mix(p.grip[j],torso.unrot(w-hero.shoulder[j]),s(2035,2060,f));}
 p.grip[1]=mix(p.grip[1],path(f,{{2080,{12,-7,3}},{2125,{14.75f,-.45f,1.42f}},{2164,{10.84f,-8.44f,2.814f}},{2210,{9.13f,-10.61f,4}}}),s(2061,2094,f));
 p.overridePalm[0]=true;
 V rotation=path(f,{{2035,{29,34,97}},{2051,{37,21,131}},{2061,{53,5,124}},{2071,{56,-14,110}},{2081,{49,-9,49}},{2091,{36,-12,7}},{2101,{14,-7,-15}},{2122,{-4,10,-15}},{2147,{3,17,-13}},{2159,{5,21,-18}},{2175,{-3,23,-27}},{2209,{-7,20,-39}}});
 p.palms[0]=T{view.right(),view.up(),-view.forward(),{}}*rz(rotation.z)*ry(rotation.y)*rx(rotation.x)*scale(1.004f+.208f*s(2116,2138,f));
 V elbow=path(f,{{2050,{.26f,-.192f}},{2061,{.219f,.006f}},{2081,{.183f,.198f}},{2103,{.113f,.271f}},{2122,{.067f,.435f}},{2142,{-.043f,.806f}},{2168,{-.101f,.987f}},{2210,{-.04f,.964f}}});
 hero.aimElbow(p,view,0,elbow,.998f*s(2041,2057,f));
 if(Reach::weight(f)>0){
 float w=Reach::weight(f);
 auto key=Reach::sample(f);auto goal=Reach::palm(key,view);
 auto&k=p.palms[0];
 auto a=unit(mix(k.x,goal.x,w)),v=unit(mix(k.y,goal.y,w)),z=unit(cross(a,v));
 float size=mix(len(k.x),key.size,w);
 k=T{a,cross(z,a),z,{}}*scale(size);
 p.grip[0]=mix(p.grip[0],torso.unrot(key.wrist-hero.shoulder[0]),w);
 p.elbowHint[0]=mix(p.elbowHint[0],unit(torso.unrot(key.elbow-hero.shoulder[0])),w);}
 V nearElbow=path(f,{{2051,{.891f,.33f}},{2087,{.876f,.477f}},{2102,{.843f,.436f}},{2123,{.799f,.661f}},{2148,{.741f,.752f}},{2175,{.703f,.88f}},{2209,{.654f,.906f}}});
 hero.aimElbow(p,view,1,nearElbow,.971f*s(2063,2101,f));
 // Pin shoulder -> elbow -> wrist to distinct viewing rays. The elbow
 // passes behind the plane of the shoulder. Choose the other branch at
 // the wrist to recover foreshortening as the forearm swings towards us.
 if(f>=2022){
 V uvElbow=path(f,{{2022,{988,74}},{2040,{907,169}},{2051,{811,184}},{2062,{762,217}},{2072,{754,223}},{2091,{779,223}},{2106,{729,262}},{2118,{699,292}},{2130,{681,339}},{2141,{675,376}},{2158,{664,445}},{2175,{661,488}},{2198,{655,491}},{2210,{648,494}}});
 V uvHand=path(f,{{2022,{1248,292}},{2040,{1080,408}},{2061,{961,459}},{2072,{888,406}},{2081,{902,418}},{2091,{1031,394}},{2106,{981,412}},{2118,{969,349}},{2130,{961,413}},{2141,{926,472}},{2158,{889,621}},{2175,{855,654}},{2198,{829,702}},{2210,{807,724}}});
 auto solve=[&](V p,V xy,float length,float sign){
 V r=view.ray(xy.x/960,xy.y/540);
 V delta=p-view.eye;
 float d=dot(delta,r),gap=length*length-dot(delta,delta)+d*d;
 float soft=sqrtf(.5f*(gap+sqrtf(gap*gap+2.34f)));
 V a=view.eye+r*(d+sign*soft);
 return p+unit(a-p)*length;};
 V root=hero.shoulder[1];
 V el=solve(root,uvElbow,7.92f,1.f);
 V wrist=solve(el,uvHand,7.03f,-1.f);
 float w=s(2022,2054,f);
 p.grip[1]=mix(p.grip[1],torso.unrot(wrist-root),w);
 p.elbowHint[1]=mix(p.elbowHint[1],torso.unrot(el-root)/7.92f,w);
 }
 }
 hero.draw(b,p);
 light.sun={.73f,.74f,-.583f};light.shadowRadius=41;light.fog=.0027f;
 light.spark=Atrium::glint();light.lensGlare=.794f*s(2002,2127,f);
 city.reveal(f);if(f<2030)fx.dust(f,{-7,1,3},{12,4.3f,7},32,.61f*s(2030,1980,f));
 }
 // Constrain the two ends of a rigid car to observation rays. The projected
 // length alone leaves one DOF free (rotation into depth). Fit that motion
 // separately, in eye-space. Only the shot camera feeds this solve.
 V carDirection(float f){
 V a=path(f,{{1460,{184,208}},{1476,{97,204}},{1488,{69,179}},{1498,{249,106}},{1508,{223,89}},{1517,{226,71}},{1526,{228,79}},{1534,{238,104}},{1542,{205,114}},{1551,{114,106}},{1556,{90,121}},{1562,{55,105}},{1572,{49,101}},{1582,{59,104}},{1586,{75,111}}});
 V r=cam.ray(a.x/276,a.y/155);
 V offset=monster.bite-cam.eye;float z=dot(offset,r);
 float disc=14.46f*14.46f-dot(offset,offset)+z*z;
 float depth=z-sqrtf(.5f*(disc+sqrtf(disc*disc+28.f)));
 V constrained=unit(r*depth-offset);
 V d=unit(path(f,{{1430,{.74f,-.91f,-.52f}},{1473,{.6f,-.77f,-.6f}},{1486,{.08f,-1,-.96f}},{1504,{-.67f,-.53f,-.71f}}}));
 return unit(mix(d,constrained,s(1460,1475,f)));
 }
 void airborneTrain(float f){
 if(f<1586){
 V d=carDirection(f);
 float bank=12+16*sinf(f*.118f);
 V center=monster.bite+d*5.61f;
 prop.rail(center,d,bank);
 V trailing=unit(d+V{.024f,-.38f,.251f});
 float bend=s(1506,1548,f);
 prop.rail(center+d*9.14f+trailing*8.93f,trailing,bank+13+28*bend);
 return;
 }
 V q=path(f,{{1586,{93,94,30}},{1595,{103,69,29}},{1602,{118,55,27}},{1612,{115,41,27}},{1620,{126,35,30}},{1631,{125,35,37}},{1643,{141,22,54}},{1650,{146,13,73}},{1655,{138,16,91}},{1661,{135,16,135}},{1665,{126,19,220}},{1669,{96,8,420}},{1670,{76,2,560}}});
 V r=path(f,{{1586,{-.64f,-.373f,12}},{1597,{-.334f,-.332f,76}},{1605,{-.03f,-.265f,91}},{1622,{.116f,-.212f,221}},{1632,{-.014f,-.132f,323}},{1646,{-.229f,-.039f,364}},{1656,{-.31f,.011f,406}},{1670,{-.36f,.113f,378}}});
 auto ray=[&](float t){
 V a=cam.ray((q.x+t*q.z)/244.f,(q.y+t*q.z*r.x)/137.f);
 return a*((1+t*r.y)/dot(a,cam.forward()));};
 V a=ray(-.5f),c=ray(.5f);float span=17.7f/len(c-a);
 V mid=cam.eye+(a+c)*(.5f*span);
 float u=s(1586,1596,f);
 V d=unit(mix(carDirection(1586),-unit(c-a),u));
 V p=mix(monster.bite+d*5.61f,mid,u);
 float rolling=mix(12+16*sinf(f*.118f),r.z,u);
 prop.rail(p,d,rolling);
 if(f<1599){
 V follow=unit(d+V{.024f,-.38f-.46f*u,.251f});
 prop.rail(p+d*9.14f+follow*(8.93f+u*7.f)-Y*(22.f*u*u),follow,rolling+13+28*(1-u));}
 }
 void evaluate(float frame,int study=0,float orbit=0,float relight=0,const Correction* fitted=nullptr){
 Correction fine=study?Correction{}:(fitted?*fitted:Correction::sample(frame));
 if(frame>=1950&&frame<2210)for(int k=0;k<7;k++)fine[k]=0;
 if(frame>=2776&&frame<2879)for(int k=0;k<7;k++)fine[k]*=.23f;
 if(frame>=2282&&frame<2407)for(int k=0;k<7;k++)fine[k]*=.062f+.938f*s(2380,2407,frame);
 if(frame>=1745&&frame<1950)for(int k=0;k<7;k++)fine[k]=0;
 if(frame>=3086&&frame<3177){for(int i=0;i<=6;i++)fine[i]*=.109f;}
 if(frame>=3351&&frame<3502)for(int k=0;k<=6;k++)fine[k]*=.134f;
 if(frame>=3249&&frame<3351)for(float&v:fine.x)v*=.624f;
 if(frame>=697&&frame<941)for(int i=0;i<7;i++)fine[i]*=.112f;
 if(frame>=1092&&frame<1161)for(int i=0;i<7;i++)fine[i]*=.057f;
 if(frame>=941&&frame<1092)for(auto&v:fine.x)v=0;
 if(frame>=359&&frame<697)for(int k=0;k<=6;k++)fine[k]*=.146f;
 if(frame>=90&&frame<325)for(float&v:fine.x)v*=.123f*s(131,161,frame);
 b.reset();cam=Camera{};light=LightState{};
 if(!study){if(frame<90||frame>=3849||(frame>=3502&&frame<3551))light.fade=0;
 else if(frame<1670)StreetScenes{b,prop,people,city,monster,cam,light,fx,letters,fine}.run(frame);
 else if(frame>=3551)letters.title(frame,4,cam,light);
 else if(frame>=1670&&frame<1745)letters.title(frame,1,cam,light);
 else if(frame>=2210&&frame<2282)letters.title(frame,2,cam,light);
 else if(frame>=3177&&frame<3249)letters.title(frame,3,cam,light);
 else if(frame>=1745&&(frame<1950||frame>=2282))Battle{b,hero,monster,cam,light,city,fx,letters,fine,prop,glass}.run(frame);
 else reveal(frame,fine);
 if(!light.card&&light.fade>0)fine.lens(cam,light);
 // Smooth clearance from the street surface and from the swept collision
 // volume of the falling creature and the foreground taxi.
 auto smoothMax=[](float a,float b,float r){return .5f*(a+b+sqrtf((a-b)*(a-b)+r*r));};
 if((frame>=1745&&frame<1950)||(frame>=2282&&frame<3502)){
 cam.eye.y=smoothMax(cam.eye.y,1.26f,.31f);
 if(frame>=3406)cam.eye.z=mix(cam.eye.z,smoothMax(cam.eye.z,39.f+41.6f*s(3422,3455,frame),2.3f),s(3406,3422,frame));}
 V drift=shakeResidual(frame);cam.shiftX+=drift.x;cam.shiftY+=drift.y;
 if(frame>=1460&&frame<1670)airborneTrain(frame);
 #ifndef FITTING_PULSE
 if(((frame>=2437&&frame<2776)||(frame>=3396&&frame<3453))&&!b.items[monster.dorsal].empty()){
 V control=pulseCorrection(frame);
 cam.shiftX+=control.x;cam.shiftY+=control.y;
 b.items[monster.dorsal].front().tint.w*=control.z;
 }
 #endif
 if(frame>=3092&&frame<3177){
 V m=Marks::sample(frame,1,3092,3176,.64f);
 if(m.x>0)cam.align(hero.gemPoint,m.x,m.y,.148f*s(3092,3095,frame));}
 if(frame>=2905&&frame<3086){
 V e=LensSolver::eyeTarget(frame,Marks(frame)),q=cam.project(hero.eyePoint);
 float k=.87f*s(2905,2916,frame);
 cam.shiftX+=k*clamp(e.x-q.x,-.161f,.161f);cam.shiftY+=k*clamp(e.y-q.y,-.204f,.204f);
 }}else if(study==1||study==2){
 HeroRig::Pose p;p.look={-3,12,0};
 p.grip[0]={-6,-.5f,11};p.reach=1;p.curl[0]=0;
 hero.draw(b,p);cam=study==1?Camera{{1,24,66},{0,21,0},41}:Camera{{-8,35,19},{0,37,0},33};
 }else{
 monster.draw(b,T{},.87f,0,frame,0,0,.68f);
 cam=study==3?Camera{{48,25,76},{0,22,6},40}:Camera{{26,28,37},{0,34,19},39};}
 if(study)light.calibrated=false;
 if(study)b.cube(T{},{0,-.3f,0},{360,.6f,360},Street,{.44f,.4f,.39f});
 cam.eye=cam.target+ry(orbit).rot(cam.eye-cam.target);
 // Focus distance in metres and maximum circle of confusion as a fraction of image height.
 if(!study&&!light.card){
 auto focus=[&](float z,float r){light.distance=z;light.aperture=r;};
 auto distance=[&](V p){return max(.08f,dot(p-cam.eye,cam.forward()));};
 if(frame>=325&&frame<359)focus(2.77f,.0048f);
 else if(frame>=359&&frame<462)focus(5.1f,.0048f);
 else if(frame>=697&&frame<804)focus(4.61f,.0049f);
 else if(frame>=804&&frame<858)focus(6.72f,.0034f);
 else if(frame>=858&&frame<941)focus(2.31f,.0058f);
 else if(frame>=941&&frame<1035)focus(.627f,.0047f);
 else if(frame>=1035&&frame<1092)focus(.211f,.0147f);
 else if(frame>=1092&&frame<1161)focus(16,.0032f);
 else if(frame>=1161&&frame<1237)focus(3.32f,.0047f);
 else if(frame>=1237&&frame<1314)focus(1.74f,.0041f);
 else if(frame>=1314&&frame<1439)focus(mix(2.1f,12,s(1314,1420,frame)),.0034f);
 else if(frame>=1459&&frame<1501)focus(distance(monster.bite),.0031f);
 else if(frame>=1950&&frame<2080)focus(15,.0027f);
 else if(frame>=2080&&frame<2210)focus(distance(hero.eyePoint)*.761f,.0023f);
 else if(frame>=2282&&frame<2399)focus(distance(monster.snout),.0058f);
 else if(frame>=2879&&frame<3086)focus(.55f*distance(hero.eyePoint)+.45f*distance(monster.grip),.0034f);
 else if(frame>=3249&&frame<3351)focus(distance(monster.eyePoint)*.83f,.0032f);
 }
 if(!b.items[hero.chest].empty()){
 auto&T=hero.chestSpace;
 light.sphere(hero.skullPoint,1.55f);
 light.sphere(T({0,7.13f,0}),2.57f);
 light.sphere(T({0,1,0}),2.36f);
 for(int i=0;i<2;i++){
 V a=hero.shoulder[i],e=hero.elbows[i],w=hero.wrists[i];
 light.sphere(T({i?2.f:-2.f,10.34f,.16f}),2.393f);
 light.sphere(a,1.54f);light.sphere(mix(a,e,.439f),1.432f);
 light.sphere(e,1.09f);light.sphere(mix(e,w,.357f),1.19f);
 light.sphere(w,.716f);light.sphere( hero.handPose[i]({0,1.197f,0}),1.021f);
 light.sphere(mix(T({i?1.9f:-1.9f,0,0}),hero.knees[i],.388f),2.06f);
 }
 if(!b.items[monster.dorsal].empty()){
 light.sphere(monster.headBase,-5.74f);
 light.sphere(monster.snout,-3.84f);
 light.sphere(monster.shoulders[0],-6.58f);
 light.sphere(monster.shoulders[1],-6.58f);
 light.sphere(monster.grip,-1.21f);}
 }
 light.sun=ry(relight).rot(light.sun);fx.sortPuffs(cam);
 }
};
