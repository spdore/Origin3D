#pragma once
#include "geometry.h"
#include "anatomy.h"
struct Beast{
 int dorsal;
 // One continuous dorsal mantle. The outer plates overlap the broad muscular
 // trunk. Its UVs are stable in material space through the whole somersault.
 static V mantle(float x,float y,float v){
 V q=path(v,{{0,{.91f,11.1f,1.81f}},{.05f,{6.3f,11.2f,4.14f}},{.124f,{9.19f,11.72f,7.08f}},
 {.25f,{11.44f,10.34f,10.31f}},{.483f,{11.82f,9.66f,9.76f}},{.648f,{10.93f,7.26f,8.49f}},{.81f,{9.71f,5.71f,8.61f}},
 {.937f,{7.15f,4.03f,6.73f}},{1,{.97f,2.1f,1.17f}}});
 float u=abs(x),t=6.99f*v+.29f*u-.182f*u*u+.046f*sinf(11*x+7.1f*v);
 float tier=powf(.5f+.5f*cosf(t*2*PI),2.31f);
 float ridges=(1.16f*tier+.57f*bell((u-.589f)/.176f)+.97f*bell(u/.299f)*(.42f+tier)-.46f*bell((u-.32f)/.094f))*s(.14f,.88f,y);
 float w=anatomy::shell(x,y,2*v-1);
 float fold=.27f*sinf(91*v+9*u+1.72f*sinf(14*x+6*v))+.123f*sinf(192*v+21*x);
 return {x*q.x*w,q.y+w*y*q.z+ridges+fold,16.1f-39.12f*v-1.21f*powf(u,2.3f)};
 }
 int hide,cranium,muzzle,horn,shield,plate,fang,ridge;
 T cranial;V iris;
 V eyePoint,snout,spine,tip,claw,grip,origin,bite,forearm[2],orbits[2],mandibleTip,shoulders[2],headBase,upperLip;
 Beast(Batch&b){
 dorsal=b.lathe("segmented dorsal mantle",134,182,mantle);
 fang=b.lathe("enamel",14,11,[](float x,float z,float t){
 float r=.984f*powf(1-t,.694f)*(1+.057f*cosf(t*31));
 return V{x*r+.11f*t*t,t,z*r+.798f*t*(1-t)+.635f*t*t};});
 ridge=b.lathe("temporal wrinkle",9,14,[](float x,float z,float t){
 float r=powf(max(.0001f,sinf(PI*t)),.573f)*(.816f+.096f*sinf(21*t));
 return V{x*r+.623f*sinf(4.41f*t),t,z*r+.51f*sinf(3*t)};});
 auto rough=[](V p){return p*anatomy::shell(p.x,p.y,p.z);};
 hide=b.ellipsoid("folded hide",56,40,rough);
 cranium=b.lathe("continuous brow, snout and cheeks",132,178,anatomy::skull);
 muzzle=b.lathe("mandibular ridges",76,112,anatomy::mandible);
 horn=b.lathe("curving striated nasal horn",54,79,anatomy::horn);
 shield=b.ellipsoid("armored spine",28,22,[&](V p){V q=rough(p);return V{q.x*(1-.61f*p.y),q.y,q.z-.35f*p.y*p.y};});
 plate=b.ellipsoid("scute",15,11,[&](V p){V q=rough(p);return V{q.x,q.y+.5f*q.z*q.z,q.z};});
 }
 static T spinePose(T root,float f,float twist){
 return root*tr({0,22,0})*rx(7+cosf(f*.065f)*1.5f)*ry(twist*.36f);}
 static T neckPose(T body,float f,float twist,float swivel,float mouth,float headLift,float nod){
 return body*tr({0,5,8.3f})*ry(twist+swivel)*rx(-12+sin(f*.13f)*4-7*mouth-headLift+nod);}
 static T skullPose(T neck,float mouth){
 return neck*tr({0,1.25f,6.58f})*rx(-mouth*7+7);}
 static T hornPose(T skull){return skull*tr({0,2.57f,9.53f})*rx(78.f);}
 struct ArmBend{float swing,pitch,elbowSwing,elbowPitch;};
 struct Contact{
  ArmBend arm[2];
  float leg[2],tailPitch,nod;
 };
 static T shoulderPose(T body,float side,float strike,float f){
 return body*tr({side*11.9f,4.33f,1.51f})*ry(side*(17.f-25*strike))*rx(45.f-strike*74.f+8.f*sinf(f*.099f+side));}
 static T elbowPose(T shoulder,float side,float strike){
 return shoulder*tr({side*1.7f,0,11})*ry(-side*39)*rx(19-45*strike);}
 void draw(Batch&b,T root,float mouth,float twist,float f,float strike,float stride,float light,float headLift=0,float swivel=0,float nod=0,const Contact*contact=nullptr){
 Batch::ActorScope actor(b,Batch::Actor::beast);
 auto lump=[&](T m,V c,V r,int shape,V color=white){b.put(shape,m*tr(c)*sc(r),Hide,color);};
 T body=spinePose(root,f,twist);
 actor.part("trunk");
 lump(body,{0,0,-4},{13,15.3f,17.5f},hide);
 actor.part("belly");
 lump(body,{0,-4,6},{10.6f,11,10},hide,{.74f,.66f,.56f});
 for(int j=0;j<7;j++){
 T ring=body*tr({0,2.1f-j*1.74f,10.25f-j*.27f})*rx(j*3.f);
 lump(ring,{0,0,0},{9.f-j*.44f,1.86f,5.83f},plate,{.78f,.72f,.65f});}
 actor.part("back");
 b.put(dorsal,body,Back,{.793f,.782f,.761f},light);
 for(int j=0;j<7;j++){
 float v=.142f+.1036f*j;
 for(float side:{-1.f,1.f}){
 float a=side*(.169f+.083f*sinf(9.37f*j));
 V pos=mantle(sinf(a),cosf(a),v);
 if(light>.21f)b.put(b.plume,tr(body(pos)+unit(body.y)*.32f)*sc({2.39f,2.01f,.051f*light}),1,{1.17f,.008f,.031f},noise(j*829+51));
 T rim=body*tr(mantle(side*.827f,.562f,v))*rx(-12.f-39.f*v)*rz(-side*21);
 lump(rim,{0,-1.47f,0},{2.61f,3.4f,3.2f},shield,{.871f,.83f,.801f});}}
 spine=body({0,17.2f,1.7f});
 actor.part("tail");
 float over=s(2393,2470,f)*s(2588,2563,f);
 T tail=body*tr({0,0,-15})*ry(68*over)*rx(-22-21*over);
 float shoot=s(3387,3400,f)*s(3461,3448,f);
 if(shoot>0){
 V dir=unit(path(f,{{3392,{.41f,1,-.3f}},{3399,{.51f,.78f,.46f}},{3404,{.99f,-.035f,.59f}},{3409,{.69f,-.432f,.179f}},{3413,{.72f,-.17f,.528f}},{3418,{.58f,.63f,.53f}},{3425,{.643f,.629f,.372f}},{3435,{1,.25f,.66f}},{3449,{.86f,-.039f,-.51f}},{3460,{.22f,-.16f,-1}}}));
 // Lift the tip over the helmet during the fast part of the throw.
 if(contact&&f>3403&&f<3419)dir=unit(dir+Y*(.35f*s(3403,3409,f)*s(3419,3412,f)));
 V toward=unit(mix(-unit(tail.z),dir,shoot));
 V right=unit(cross(toward,abs(toward.y)>.976f?Z:Y));
 tail={right,cross(right,toward),-toward,tail.o};}
 // Bend the chain at its attachment. Rotate the full basis so the tip
 // clears the ground while all segments retain their length and roll.
 if(contact&&contact->tailPitch!=0){
  V a=unit(cross(-tail.z,Y));
  float q=contact->tailPitch*rad;
  auto turn=[&](V p){V v=cross(a,p);return p+sinf(q)*v+(1-cosf(q))*cross(a,v);};
  tail={turn(tail.x),turn(tail.y),turn(tail.z),tail.o};
 }
 for(int i=0;i<12;i++){
 float r=6.45f-.47f*i;
 tail=tail*ry(6*sinf(.08f*f-.55f*i)+3)*rx(mix(i<3?-4.f:7.f,1.76f*sinf(f*.184f-i*.36f),shoot));
 lump(tail,{0,0,-2},{r,r,5.4f},hide);
 b.thorn(tail,{0,r*.62f,-1},{0,r*1.48f,-3},r*.47f,Hide);
 tail=tail*tr({0,0,-3.68f});}
 actor.part("neck");
 T neck=neckPose(body,f,twist,swivel,mouth,headLift,nod);
 lump(neck,{0,1,2},{8.8f,9.1f,10.75f},hide);
 T skull=skullPose(neck,mouth);
 actor.part("head");
 b.put(cranium,skull,Hide);
 cranial=skull;headBase=skull.o;upperLip=skull({0,-.88f,12.81f});
 T nose=hornPose(skull);
 actor.part("horn");
 b.put(horn,nose*sc({2.54f,11.6f,-11.6f}),Horn);
 tip=nose({0,11.6f,-4.18f});grip=nose({0,6.15f,-.605f});origin=nose.o;
 snout=skull({0,0,10});eyePoint=skull({0,2.9f,7.6f});
 T jaw=skull*tr({0,-1.8f,.14f})*rx(2+mouth*39);
 actor.part("jaw");
 bite=mix(skull({0,-1.29f,10.41f}),jaw({0,.82f,10.41f}),.5f);
 b.put(muzzle,jaw,Hide,{.921f,.86f,.775f});
 mandibleTip=jaw({0,-.737f,12.1f});
 b.oval(jaw,{0,.55f,6.5f},{3.98f,.83f,5.37f},Maw);
 b.oval(skull,{0,-1.19f,6.1f},{4.2f,.42f,6.38f},Maw);
 b.oval(skull,{0,-2.6f,3.69f},{4.36f,3.41f,2.91f},Maw,{.27f,.19f,.22f});
 for(int i=1;i<=6;i++){float a=i/7.f;
 V p=mix(skull({0,-1.36f,7.77f}),jaw({0,.933f,7.33f}),a);
 b.oval(tr(p)*T{skull.x,skull.y,skull.z,{}},{0,0,-1.41f},{2.83f,.99f,1.03f},Maw,{.169f,.146f,.133f});}
 b.oval(jaw,{0,1.12f,6.9f},{2.12f,.519f,4.47f},Maw,{.826f,.516f,.583f});
 for(float side:{-1.f,1.f}){
 // Continuous, uneven gum lines. The fang roots are sunk into these ridges.
 actor.part("jaw");
 for(int i=0;i<17;i++){
 int j=13*i+(side>0?3:19);
 float a=(i+.32f+.18f*noise(j))/17*1.92f;
 float x=side*4.018f*sinf(a)*(1-.147f*cosf(a)),z=6.61f+5.69f*cosf(a);
 float h=(.41f+.719f*noise(j+11))*(i==6||i==2||i==8?1.53f:1.f);
 float r=.149f+.191f*noise(j+19);
 float tilt=.16f+.36f*noise(j+31);
 V p={x,-1.068f+.21f*sinf(a*4),z};
 V q={x*.904f,.819f-.197f*cosf(a*2),z*.951f-.081f};
 b.blob(skull,p,{.628f,.221f,.716f},Maw,{.247f,.41f,.346f});
 b.blob(jaw,q,{.532f,.242f,.682f},Maw,{.384f,.45f,.463f});
 auto tooth=[&](T base,V start,V stop,float radius){
 b.put(fang,base*axis(start,stop)*sc({radius,len(stop-start),radius}),Teeth,white,noise(j+74));};
 tooth(skull,p,p+V{(.074f-.334f*noise(j+21))*side,-h-.23f,-tilt+.416f*cosf(a)},r);
 tooth(jaw,q,q+V{-.171f*side,h*.792f+.277f,-.26f+.263f*cosf(a)},r*.82f);
 }
 actor.part("head");
 for(int i=0;i<6;i++){
 float a=.746f*i;
 T r=skull*tr({side*(5.96f+.235f*i),1.23f+.476f*sin(a),-.77f-1.19f*i})*ry(side*79)*rz(-side*(38-i*3.673f));
 float size=.672f+.232f*noise(i+7);
 lump(r,{0,0,0},{2.068f*size,3.28f*size,1.38f},plate);
 for(int z=-1;z<=1;z++){
 b.put(ridge,r*tr({.354f*z,-1.536f,.833f})*rx(-5.184f)*rz(7*side)*sc({.299f,3.831f,.428f}),Hide,{.819f,.768f,.713f});}}
 T eye=skull*tr({side*4.31f,2.27f,7.181f})*ry(side*61)*rz(side*8);
 orbits[side>0?1:0]=eye.o;
 if(side>0)iris=eye({0,0,.493f});
 b.oval(eye,{0,0,-.036f},{1.21f,.54f,.441f},Black);
 b.oval(eye,{0,0,.196f},{.653f,.399f,.422f},Metal,{.24f,.122f,.044f},light);
 b.oval(eye,{0,0,.493f},{.254f,.233f,.174f},Pupil);
 b.blob(eye,{-.023f,.019f,.641f},{.051f,.176f,.044f},Black);
 b.blob(eye,{-.127f,.104f,.655f},{.048f,.042f,.037f},Light,{.31f,.332f,.359f});
 for(int lid:{-1,1}){
 T turn=eye*tr({-.06f,.392f*lid,.327f})*rz(-9.f*side);
 lump(turn,{},{1.461f,.266f,.268f},plate);
 for(int j=0;j<2;j++)b.put(ridge,turn*tr({-1.47f,lid*(.197f+.237f*j),-.06f})*rz(-88)*sc({.163f,3.19f,.155f}),Hide);}
 for(int n=0;n<3;n++){
 T a=skull*tr({side*(1.89f+1.26f*n),5.039f,-1.23f+n*.337f})*rx(-49)*rz(-side*(19+11*n));
 b.put(shield,a*sc({1.63f,2.068f,2.357f}),Hide);}
 b.oval(skull*tr({side*1.635f,2.318f,12.438f})*ry(46*side)*rz(23*side),{},{.322f,.131f,.329f},Black);
 actor.part(side>0?"right_arm":"left_arm");
 int k=side>0?1:0;
 T shoulder=shoulderPose(body,side,strike,f);
 if(contact)shoulder=shoulder*ry(side*contact->arm[k].swing)*rx(contact->arm[k].pitch);
 shoulders[side>0?1:0]=shoulder.o;
 lump(shoulder,{0,0,0},{6.22f,6.03f,7.58f},hide);
 lump(shoulder,{side*1.35f,.2f,5.8f},{4.52f,4.54f,7.05f},hide);
 T elbow=elbowPose(shoulder,side,strike);
 if(contact)elbow=elbow*ry(side*contact->arm[k].elbowSwing)*rx(contact->arm[k].elbowPitch);
 actor.part(side>0?"right_forearm":"left_forearm");
 forearm[side>0?1:0]=elbow({0,0,5.78f});
 lump(elbow,{0,0,4.5f},{4.24f,4.32f,8.11f},hide);
 for(int k=0;k<22;k++){
 float a=k*2.398f;V v={sinf(a),cosf(a),0};V p=v*3.37f+Z*(.47f*k);
 b.put(plate,elbow*tr(p)*rz(-a/rad)*sc({1.692f,1.569f,2.05f}),Hide);
 b.thorn(elbow,p+v*.82f,p+v*(1.92f+noise(k)*1.6f)-Z*1.38f,1.16f,Claw);
 }
 T hand=elbow*tr({0,0,11});
 actor.part(side>0?"right_claw":"left_claw");
 if(side>0)claw=hand.o;
 lump(hand,{0,0,0},{4.54f,2.74f,4.3f},hide);
 for(int k=-2;k<=2;k++){
 V p={k*1.46f,0,2.9f-.34f*abs(k)};
 b.limb(hand,p,p+V{k*.47f,-1.77f,3.6f},1.14f,1.17f,Hide);
 b.thorn(hand,p+V{k*.43f,-1.5f,3.25f},p+V{k*.58f,-4.2f,4.48f},.85f,Claw);}
 T hip=root*tr({side*8.3f,16,-4})*ry(side*12);
 actor.part(side>0?"right_leg":"left_leg");
 float gait=side*stride;
 // Flex the leg above the ankle. The calf, sole and claws stay together.
 V rise=contact?Y*contact->leg[k]:V{};
 hip.o=hip.o+.22f*rise;
 lump(hip,{side*1.12f,-3.57f,2+gait},{5.95f,8.32f,6.52f},hide);
 hip.o=hip.o+.78f*rise;
 lump(hip,{side*1.61f,-9.69f,3.3f+gait},{4.37f,6.73f,4.3f},hide);
 lump(hip,{side*1.61f,-13.73f,5.1f+gait},{4.8f,2.43f,6.3f},hide);
 for(int z=-2;z<=2;z++){V p={side*1.74f+z*1.58f,-14,8+gait};b.thorn(hip,p,p+V{z*.35f,-1.66f,5.05f},1.24f,Teeth);}
 }}
};
