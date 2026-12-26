#pragma once
#include "geometry.h"
#include "digits.h"
#include "hand.h"
#include "reach.h"
#include "mask.h"
#include "pelvis.h"
#include "sole.h"
struct HeroRig{
 shell::Head helmet;
 int chest,palm,crystal,socket;
 torsoForm::Sole footwear;
 V eyePoint,gemPoint,skullPoint,wrists[2],shoulder[2],soles[2],elbows[2],knees[2];T chestSpace;
 torsoForm::Neck neck;
 torsoForm::Pelvis pelvis;
 palmSkin::Skin glove[2];
 Batch::Section armLive[2],legLive[2];
 V leftPads[5]{};
 Fingers::Chain fingers[2][5]{};float residual[2]{};T handPose[2];
 HeroRig(Batch&b):helmet(b){
 chest=neck.rigid(b);
 socket=b.lathe("timer | rolled titanium socket",88,29,[](float x,float z,float h){
 V v=path(h,{{0,{.693f,-.131f}},{.25f,{.691f,.138f}},{.4f,{.657f,.212f}},{.54f,{.623f,.261f}},{.58f,{.607f,.272f}},{.641f,{.596f,.259f}},{.72f,{.577f,.279f}},{.883f,{.54f,.287f}},{1,{.509f,.247f}}});
 return V{x*v.x,z*v.x,v.y};});
 crystal=b.lathe("timer | biconvex crystal",72,36,[](float x,float z,float h){
 float r=.538f*cosf(h*PI*.5f);
 float p=.274f+.203f*sinf(h*PI*.5f);
 return V{r*x,r*z,p};});

 footwear.make(b);
 neck.build(b);pelvis.create(b);
 for(auto&g:glove)g.build(b);
 palm=glove[0].palm.shape;
 for(auto& m:armLive)m=b.flexible("integrated deltoid to wrist",torsoForm::Neck::loop,76);
 for(auto& m:legLive)m=b.flexible("quadriceps to ankle",torsoForm::Pelvis::legs,66);
 pelvis.bind(legLive);
 for(auto&m:armLive)b.sculpt(m,1);
 for(auto&m:legLive)b.sculpt(m,2);
 }
 void head(Batch&b,T h,float open){
 skullPoint=h.o;eyePoint=h({0,.46f,1.81f});
 helmet.draw(b,h,open);}
 static V hinge(V a,V endpoint,float l,float m,V hint){
 V d=unit(endpoint-a);float L=clamp(len(endpoint-a),abs(l-m)+.01f,l+m-.02f);
 float f=(l*l-m*m+L*L)/(2*L);
 return a+f*d+unit(hint-dot(hint,d)*d)*sqrtf(max(0.f,l*l-f*f));}
 void hand(Batch&b,T hand,float side,float curl,float reach,const Fingers::CameraGuide&guide){

 int which=side>0;
 handPose[which]=hand;
 auto* pose=fingers[which];
 for(int j=0;j<5;j++){
 pose[j]=Fingers::articulate(j,side,curl,reach,hand,guide);
 if(side<0)pose[j]=Fingers::refine(guide,hand,j,pose[j]);}
 if(side<0&&Reach::weight(guide.frame)>0)Reach::merge(Reach::sample(guide.frame),pose,Reach::weight(guide.frame));
 Fingers::knuckles(pose,side);
 for(int k=0;k<12;k++){
 float gap=residual[which]=Fingers::separate(pose);if(gap<.0004f)break;}
 for(int j=0;j<5;j++)if(side<0)leftPads[j]=hand(pose[j].e);
 glove[which].pose(b,chestSpace,hand,side,wrists[which]-elbows[which],pose,armLive[which]);
 }
 struct Pose{
 Fingers::CameraGuide guide{};
 V seat={},center={0,21,0},chestRot={},look={},feet[2]={{-5,1,2},{5,1,-2}},grip[2]={{-9,-4,4},{9,-4,4}};
 V elbowHint[2]={{-.6f,-1.f,-.65f},{.6f,-1.f,-.65f}};T palms[2]{};bool overridePalm[2]{};float kneeOut=.46f,yaw=0,curl[2]={.5f,.55f},reach=0,open=0;
 float hipFold[2]{};
 };
 T place(const Pose&p)const{return tr(p.center)*ry(p.yaw)*ry(p.chestRot.y)*rx(p.chestRot.x)*rz(p.chestRot.z);}
 T mask(const Pose&p,T torso)const{
 return torso*tr(p.seat+V{0,16.5f,0})*ry(p.look.y)*rx(p.look.x)*rz(p.look.z)*tr({0,2.13f,.32f})*sc({.827f,.861f,.863f});}
 T timer(T torso)const{return torso*tr({0,10.74f,2.998f})*rx(-6)*scale(.679f);}
 void measure(const Pose&p){
 T t=place(p);T h=mask(p,t);eyePoint=h({0,.46f,1.81f});skullPoint=h.o;gemPoint=timer(t)({0,0,.27f});
 for(int j=0;j<2;j++){V a={j?4.39f:-4.39f,11.72f,0};shoulder[j]=t(a);wrists[j]=t(a+unit(p.grip[j])*min(14.84f,len(p.grip[j])));}}
 void aimElbow(Pose&p,const Camera&cam,int side,V screen,float weight){
 T t=place(p);
 V a={side?4.39f:-4.39f,11.72f,0};V d=unit(p.grip[side]);
 float L=clamp(len(p.grip[side]),.905f,14.84f);
 float k=(7.92f*7.92f-7.03f*7.03f+L*L)/(2*L),r=sqrtf(max(.0001f,7.92f*7.92f-k*k));
 V pivot=a+d*k,ref=unit(p.elbowHint[side]-d*dot(p.elbowHint[side],d)),v=cross(d,ref);
 float total=0;V solution{};
 for(int j=0;j<48;j++){
 float angle=2*PI*j/48;
 V hint=ref*cosf(angle)+v*sinf(angle),elbow=pivot+hint*r;
 V point=cam.project(t(elbow));
 V line=cam.project(t(mix(elbow,a+d*L,.41f)));V face=cam.project(eyePoint);
 float dx=(line.x-face.x)*1.7778f,dy=line.y-face.y;
 float x=(point.x-screen.x)*1.7778f,y=point.y-screen.y;
 float goal=side==0?s(2035,2058,p.guide.frame)*s(2210,2209,p.guide.frame):0;
 float loss=min(15.f,x*x+y*y)+mix(.122f,.0081f,goal)*(1-cosf(angle))+.88f*expf(-11*(dx*dx+dy*dy));
 float factor=expf(-min(50.f,loss*mix(9,61,goal)));
 solution=solution+factor*hint;total+=factor;}
 if(total>1e-19f)p.elbowHint[side]=unit(mix(ref,unit(solution/total),weight));
 }
 void draw(Batch&b,Pose p){
 Batch::ActorScope actor(b,Batch::Actor::hero);
 actor.part("pelvis");
 T root=tr(p.center)*ry(p.yaw),torso=root*ry(p.chestRot.y)*rx(p.chestRot.x)*rz(p.chestRot.z);
 chestSpace=torso;pelvis.pose(b,root,torso,neck);
 actor.part("chest");
 b.put(chest,torso,Body);
 actor.part("helmet");
 T h=Portrait::place(mask(p,torso),p.guide.frame);head(b,h,p.open);
 actor.part("neck");
 neck.pose(b,torso,h);
 actor.part("timer");
 T g=timer(torso);
 gemPoint=g({0,0,.27f});
 b.oval(g,{},{.72f,.705f,.3f},Black);
 b.put(socket,g,Metal,{.57f,.69f,.733f});
 b.put(crystal,g,Timer);
 for(int j=0;j<2;j++){
 float side=j?1.f:-1.f;

 V a={side*4.39f,11.72f,0},d=a+p.grip[j];
 d=a+unit(d-a)*min(14.84f,len(d-a));
 V elbow=hinge(a,d,7.92f,7.03f,p.elbowHint[j]);elbows[j]=torso(elbow);
 V u=unit(elbow-a),l=unit(d-elbow);
 V palmDir=unit(mix(unit(d-elbow),unit(V{side*.185f,.9f,.43f}),j==0?p.reach:0.f));
 V toward=p.overridePalm[j]?unit(torso.unrot(p.palms[j].y)):palmDir;
 V bridge=unit(toward+.31f*l);
 actor.part(j?"right_arm":"left_arm");
 b.deform(armLive[j],torso,{
 {0,a-u*1.91f,.08f,.08f},{.029f,a-u*1.43f,1.04f,1.21f},{.074f,a-u*.71f,1.53f,1.74f},
 {.14f,a+u*.52f,1.68f,1.88f},{.214f,a+u*1.96f,1.585f,1.722f},
 {.316f,a+u*3.69f,1.41f,1.527f},{.393f,a+u*5.138f,1.29f,1.389f},
 {.497f,elbow-u*.833f,1.072f,1.113f},{.546f,elbow,1.103f,1.072f},
 {.619f,elbow+l*1.24f,1.248f,1.25f},{.68f,elbow+l*2.34f,1.287f,1.273f},
 {.731f,elbow+l*3.31f,1.17f,1.14f},{.88f,d-l*1.05f,.814f,.84f},
 {.922f,d-.26f*l,.777f,.761f},{.949f,d,.782f,.704f},
 {.974f,d+.416f*bridge,.716f,.631f},{1,d+.968f*toward,.347f,.32f}},ArmSurface,neck.frontAxis(side,u),white,side);
 neck.sew(b,armLive[j],j);
 shoulder[j]=torso(a);wrists[j]=torso(d);
 T palmPose=axis(d,d+palmDir,{0,0,1});
 if(p.reach<.05f||j==1)palmPose=palmPose*ry(57*side);
 if(p.overridePalm[j]){palmPose=p.palms[j];palmPose.o=torso(d);}else palmPose=torso*palmPose;
 palmPose=palmSkin::limit(palmPose,torso.rot(l));
 actor.part(j?"right_hand":"left_hand");
 hand(b,palmPose,side,p.curl[j],j?0:p.reach,p.guide);
 V hip={side*1.87f,-.22f,0},foot=p.feet[j]-Y*p.center.y;
 V knee=hinge(hip,foot,10.3f,10.45f,{side*p.kneeOut,0,1});
 soles[j]=root(foot);knees[j]=root(knee);
 V h0=unit(knee-hip),a0=unit(foot-knee);
 actor.part(j?"right_leg":"left_leg");
 b.deform(legLive[j],root,{
 {0,hip-h0*1.84f,.71f,.96f},{.063f,hip-h0*.57f,2.09f,2.29f},{.134f,hip+h0*1.127f,2.23f,2.54f},
 {.224f,hip+h0*3.45f,2.264f,2.498f},{.33f,hip+h0*5.95f,1.934f,2.057f},
 {.474f,knee-h0*1.163f,1.375f,1.49f},{.524f,knee+Z*.153f,1.392f,1.529f},
 {.57f,knee+a0*1.02f,1.33f,1.55f},{.667f,knee+a0*3.65f-Z*.29f,1.613f,1.916f},
 {.793f,knee+a0*6.4f-Z*.25f,1.301f,1.462f},{.93f,foot-a0*.89f,1.01f,1.06f},
 {.977f,foot,1.083f,1.132f},{1,foot+a0*.62f,.694f,.81f}},LegSurface,pelvis.reference(h0),white,side);
 pelvis.attach(b,legLive[j],j,p.hipFold[j]);
 actor.part(j?"right_foot":"left_foot");
 footwear.attach(b,j,legLive[j],root,foot,a0);
 }
 pelvis.patch.relax(b,12);
 }
};
