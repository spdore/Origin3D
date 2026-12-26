#pragma once
#include "props.h"
#include "crowd.h"
#include "city.h"
#include "beast.h"
#include "effects.h"
#include "shibuya.h"
#include "lens.h"
#include "correction.h"
struct StreetScenes{
 Batch&b;Props&prop;Crowd&people;District&city;Beast&beast;Camera&cam;LightState&light;Effects&fx;Lettering&pen;Correction fine;
 void sign(T a,const string&text,float w,float h,V back,V front={.77f,.76f,.75f}){
 b.cube(a,{0,0,-.104f},{w,h,.21f},Plain,back);
 pen.print(a*tr({0,0,.02f})*sc({1,min(1.2f,h*text.size()/w*.81f),1}),text,.88f*w,1.34f,Line,front);}
 void crossing(T t,int count,float length,float width){
 float spacing=length/count;
 for(int j=0;j<count;j++){
 float u=(-.5f+(j+.5f)/count)*length;
 b.cube(t,{u,.012f,0},{spacing*.55f,.01f,width},Stripe);}
 }
 void roundTower(T t,float frame){
 b.put(b.block,t*tr({0,23,0})*sc({16,23,12}),Wall,{.41f,.47f,.48f});
 city.tower(t*tr({0,0,-7}),31,45,17,1,Glass,2);
 for(int j=-21;j<=21;j++){
 float a=j*PI/44;V v={sinf(a)*16,0,cosf(a)*12};
 b.cube(t,v+Y*22.6f,{.127f,45.3f,.14f},Metal,{1.11f,1.22f,1.34f});}
 for(float y:{6.f,11.2f,13.2f,35.4f,42.7f,46.f})
 b.put(b.block,t*tr(Y*y)*sc({16.29f,.212f,12.22f}),Metal);
 T front=t*tr({0,0,12.12f});
 sign(front*tr({0,4,0}),"TSUTAYA",13.4f,2.8f,{.053f,.06f,.066f});
 sign(front*tr({0,8.66f,0}),"STARBUCKS COFFEE",16.97f,2.8f,{.74f,.73f,.65f},{.006f,.05f,.047f});
 sign(front*tr({0,43.87f,-.01f}),"QFRONT",14.92f,3.11f,{.085f,.135f,.139f});
 T ad=front*tr({0,25,.036f});
 b.cube(ad,{},{16,10,.147f},Car,{.081f,.036f,.132f});
 for(int i=0;i<53;i++){
 float a=i*2.3999f+frame*.012f;float z=sin(i*2.17f+frame*.023f);V p={cosf(a)*4*z,sinf(a)*3.41f*z,.093f};
 b.blob(ad,p,{.36f,.37f,.032f},Light,city.signColor(i)*.65f);}
 pen.print(ad*tr({0,-.15f,.218f}),"SHIBUYA",9.62f,1.39f,Line,{.76f,.614f,.767f});
 for(int i=-9;i<=9;i++)b.cube(front,{i*.918f,24,.32f},{.094f,23,.15f},Metal);
 }
 void district(float f,bool aerial=false){
 b.cube(T{},{0,-.12f,0},{441,.227f,425},Street,{.68f,.682f,.691f});
 crossing(tr({0,0,10.5f}),26,29,8.3f);
 crossing(tr({-15,0,-6})*ry(55),22,25,6.1f);
 crossing(tr({18,0,-2})*ry(-53),28,30,6.3f);
 crossing(tr({0,0,-13.7f}),23,25,6.1f);
 for(float x:{-20.f,22.f})for(int j=0;j<7;j++){
 b.cube(T{},{x,.007f,23+j*7.f},{.127f,.014f,3.17f},Stripe);}
 for(int side:{-1,1}){
 for(int i=0;i<5;i++){
 T a=tr({side*(31.f+float(i)*16),0,-34+i*1.9f})*ry(-side*(21+6*i));
 city.tower(a,14,26+noise(13*i+side)*16,18,i+side,Concrete,3);}
 for(int i=0;i<6;i++){
 city.tower(tr({side*(34.f+noise(i+side)*7),0,3+18.f*i})*ry(-side*79),16,19+noise(8+i)*15,14,i*5+3,i%2?Concrete:Glass,2);}
 }
 if(aerial){
 city.tower(tr({-26,0,-36})*ry(19),21,36,19,1,Glass,2);
 city.tower(tr({6,0,-36})*ry(-22),27,32,22,7,Concrete,3);
 sign(tr({12,14,-21})*ry(-16),"ENERGY",14,4,{.56f,.028f,.049f});
 sign(tr({9,24,-22})*ry(-16),"IN",6,6,{.81f,.837f,.83f},{.008f,.012f,.025f});
 b.cube(T{},{49,7,-16},{69,2.82f,9.42f},Concrete,{.542f,.511f,.457f});
 for(int i=0;i<7;i++)b.cube(T{},{20+i*8.f,3,-16},{1.54f,6,3},Concrete);
 }else roundTower(tr({-3,0,-43}),f);
 T signs=tr({-27,0,-21})*ry(12);
 b.put(b.block,signs*tr({0,16,0})*sc({6.45f,16,5}),Wall);
 sign(signs*tr({0,32,5}),"BANDAI",10.22f,3.73f,{.022f,.06f,.26f});
 sign(signs*tr({0,28,5}),"SHIBUYA",10.22f,3.22f,{.024f,.226f,.052f});
 sign(signs*tr({0,19,5}),"VISION",10.22f,5.97f,{.069f,.12f,.243f});
 sign(signs*tr({0,11,5}),"TOKYO",10.22f,6.33f,{.035f,.023f,.024f});
 sign(tr({24,17,-15})*ry(-28)*rz(90),"NEWS",15,4.28f,{.72f,.733f,.77f},{.033f,.084f,.157f});
 prop.pole(tr({9.44f,0,13.96f}));prop.pole(tr({-17,0,-12})*ry(180));prop.pole(tr({-22,0,11})*ry(-36));
 city.skyline({},146,41);
 }
 void intro(float f){
 light.shadowRadius=65;light.sun={-.071f,.996f,.137f};light.fog=.00117f;
 V tilt=path(f,{{90,{79,.1f,42}},{115,{74,0,41.32f}},{138,{62,0,40.64f}},{164,{48,0,40}},{236,{17,-.19f,40}},{325,{16,-.28f,40}}});
 float y=path(f,{{117,{216}},{138,{162}},{150,{131}},{158,{110}},{166,{90}},{174,{71}},{182,{54}},{190,{41}},{198,{29}},{206,{19}},{214,{11}},{222,{6}},{230,{1.4f}},{238,{-3}},{246,{-7.38f}},{254,{-10.74f}},{269,{-12.76f}},{325,{-12.74f}}}).x;
 V center={-2.57f,46.052f,-31.f};
 cam.eye={2,1.65f,23.5f};cam.fov=tilt.z;cam.roll=tilt.y;
 float angle=atanf((center.y-cam.eye.y)/(cam.eye.z-center.z))+atanf((y/72-1)*tanf(.5f*cam.fov*rad));
 cam.target=cam.eye+rx(mix(tilt.x,angle/rad,s(111,146,f))).rot({-.006f,0,-1});
 b.cube(T{},{0,-.178f,0},{437,.34f,440},Street,{.572f,.579f,.592f});
 crossing(tr({0,0,-13.7f}),23,25,6.1f);
 crossing(tr({-15,0,-6})*ry(55),22,25,6.1f);
 crossing(tr({19,0,-3})*ry(-54),26,26,6.3f);
 Crossing{b,city,prop,pen}.scene(f);
 T bus=tr({2.413f-(f-229)*.474f,0,6.81f})*ry(9)*scale(1.191f);
 prop.bus(bus);
 pen.print(bus*tr({0,1.224f,1.313f}),"600",1.71f,1.483f,Line,{.77f,.747f,.587f});
 prop.bus(tr({-15.81f+(f-276)*.191f,0,-9.57f})*ry(-2.4f));
 for(int j=0;j<5;j++){
 float x=Crowd::wrap((f-255)*(.24f+.056f*(j%3))+(j-1)*15.72f,76);
 prop.car(tr({j%2?x:-x,0,3.12f-4.39f*j})*ry(j%2?2:181),j);}
 prop.car(tr({5.3f-.366f*(f-277),0,8.37f})*ry(3),2);
 prop.car(tr({-7.61f+.248f*(f-300),0,4.51f})*ry(184),5);
 if(f>162){
 people.milling(cam,tr({-2,0,-21}),f,165,39,4.72f,217);
 people.milling(cam,tr({22,0,6.4f}),f,91,7,12.2f,82);}
 }
 void lights(float f){
 cam={{.19f,2.95f,2.537f},{-.66f,3.493f,.12f},30.5f,-4.5f};
 light.sun={.684f,.74f,.17f};light.focus={0,4,0};light.shadowRadius=12;light.exposure=.805f;
 prop.signal(tr({-.032f,3.426f,-.138f})*ry(9)*scale(.917f),f);
 T t=tr({-3,0,-10})*ry(6)*rz(10.5f);
 city.tower(t*tr({0,0,-6}),23,28,12,4,Glass,2);
 T a=t*tr({2.79f,6.087f,.37f});b.cube(a,{},{14.84f,3.91f,.26f},Plain,{1.16f,1.01f,.838f});
 for(int j=-10;j<=10;j++)b.cube(t,{j*1.238f,6,.61f},{.112f,8,.201f},Alloy,{.42f,.498f,.48f});
 for(float y:{2.48f,3.1f,4.1f,7.96f,9.7f})b.cube(t,{0,y,.63f},{19.71f,.11f,.241f},Metal);
 T label=t*tr({2.71f,6.32f,.91f})*sc({1,1.16f,1});
 pen.print(label*tr({.021f,-.026f,-.063f}),"STARBUCKS COFFEE",12.32f,2.31f,Plain,{.013f,.024f,.019f});
 pen.print(label,"STARBUCKS COFFEE",12.32f,1.719f,Line,{.561f,.563f,.482f});
 pen.print(label*tr(Z*.103f),"STARBUCKS COFFEE",12.32f,1.22f,Plain,{.008f,.036f,.03f});
 b.rod(t,{2.74f,0,.96f},{2.74f,2.913f,.96f},.096f,Metal,{1.69f,1.03f,.29f});
 }
 void scramble(float f){
 V lens=path(f,{{359,{53.41f,14,-7.1f}},{369,{42,14.8f,-4.65f}},{379,{31.6f,15,-1.7f}},{397,{26.2f,14.47f,-2.76f}},{416,{30,13.71f,-3.1f}},{436,{37.4f,12.5f,-5}},{462,{38.41f,13.2f,-5.6f}}});
 cam.eye={.85f,.48f,7.68f};cam.target=cam.eye+(ry(lens.x)*rx(lens.y+10.18f)).rot(-Z);cam.fov=47.314f;cam.roll=lens.z;
 light.shadowRadius=43;light.focus={-6,3,-5};light.sun={-.64f,.69f,-.24f};light.exposure=.817f;
 b.cube(T{},{0,-.178f,0},{437,.34f,440},Street,{.572f,.579f,.592f});
 Crossing stage{b,city,prop,pen};
 stage.front(tr({-2.57f,0,-43}));
 stage.west(tr({-19.99f,0,-21.85f})*ry(13)*sc({.878f,.944f,.97f}));
 T corner=tr({-34.8f,0,-16})*ry(51)*sc({.826f,.881f,.841f});
 city.tower(corner,12.2f,21.36f,14.24f,13,Concrete,3);
 city.tower(corner*tr({-14.61f,0,0}),13.9f,18,13,3,Glass,3);
 sign(corner*tr({-2.4f,18.2f,7.3f}),"UC",5,4.16f,{.77f,.751f,.682f},{.021f,.061f,.189f});
 sign(corner*tr({3.8f,13,7.4f})*rz(90),"SHIBUYA",10.29f,1.91f,{.74f,.717f,.683f},{.016f,.018f,.019f});
 for(int j=0;j<5;j++)city.tower(tr({-41.f-j*12,0,-7+j*13.f})*ry(59),13.75f,11+noise(j)*6,12,j,Concrete,3);
 T curb=tr({.85f,0,7.68f})*ry(37.1f);
 T pole=curb*tr({-4.93f,2.39f,-9.91f})*ry(4);
 b.rod(pole,{},{0,6.545f,0},.081f,Metal);
 b.rod(pole,{0,5.63f,0},{4.98f,5.63f,0},.064f,Metal);
 sign(pole*tr({2.087f,5.674f,.093f}),"SHIBUYA",1.95f,.672f,{.658f,.686f,.652f},{.013f,.082f,.202f});
 b.cube(pole,{4.33f,5.49f,.032f},{1.753f,.568f,.316f},Black);
 for(int i=-1;i<=1;i++)b.blob(pole,{4.33f+i*.549f,5.491f,.201f},{.19f,.19f,.08f},i==1?Light:Plain,i==1?V{.44f,.018f,.026f}:V{.008f,.067f,.074f});
 b.put(b.cylinder,pole*tr({0,3.76f,.109f})*rx(90)*sc({.58f,.183f,.58f}),SignPaint,{.016f,.062f,.297f});
 b.rod(pole,{-.27f,4.f,.32f},{.042f,3.536f,.32f},.043f,Line);
 b.rod(pole,{.04f,3.54f,.32f},{.041f,4.079f,.32f},.039f,Line);
 people.flow(cam,curb*tr({0,0,-7.22f})*ry(90),f,37,4.74f,25,411,0,true,1);
 people.flow(cam,curb*tr({0,0,-13.2f})*ry(95),f,67,5,25,57,0,true,1);
 auto pass=[&](float when,float depth,float speed,int id){
 float x=(f-when)*speed;
 if(abs(x)>12)return;float phase=id+(f-when)*speed*4.5f;
 people.person(curb*tr({x,0,-depth})*ry(speed>0?84:-92),id,phase,1,8,8*sinf(phase*.37f),2);};
 pass(356,1.27f,.061f,111);pass(363,3.675f,-.061f,117);
 pass(373.4f,2.531f,-.075f,36);pass(384,1.421f,.087f,214);
 pass(390,3.538f,.074f,312);pass(402,2.67f,-.062f,62);
 pass(415,3.291f,.058f,33);pass(429,3.126f,.066f,17);
 pass(439,1.596f,.084f,201);pass(450,2.836f,.075f,321);pass(466,1.47f,-.087f,185);
 }
 void overhead(float f){
 cam={{2.4f,35.8f,48.14f},{.94f,4.1f,-1.78f},39.1f,-.3f};
 light.focus={0,0,2};light.shadowRadius=58;light.sun={.41f,.85f,-.06f};
 district(f,true);
 prop.tree(tr({21,0,3})*scale(1.27f),71);prop.tree(tr({-22,0,-18}),91);
 prop.bus(tr({-27,0,6})*ry(116));
 for(int i=0;i<9;i++){
 prop.car(tr({28+(i%3)*4.f,0,-8+(i/3)*5.f})*ry(91),i);
 prop.car(tr({-30+(i%3)*3.2f,0,-17+(i/3)*6.f})*ry(-63),i+7);}
 for(int k=0;k<4;k++){
 T lane=k==0?tr({0,0,10.5f})*ry(90):k==1?tr({-15,0,-6})*ry(145):k==2?tr({18,0,-2})*ry(37):tr({0,0,-13.7f})*ry(90);
 people.flow(cam,lane,f-462,131,6.65f,39,111*k,0,true,0);}
 people.flow(cam,tr({0,0,0})*ry(37),f,88,3.66f,39,851,0,true,0);
 people.milling(cam,tr({21,0,13}),f,173,10,8,512);
 people.milling(cam,tr({-20,0,11}),f,123,9,9,823);}
 void plazaFloor(){
 b.cube(T{},{0,-.129f,0},{180,.25f,170},Ground,{.47f,.49f,.498f});
 for(int k:{-1,1})for(int i=0;i<6;i++)b.cube(T{},{4.f*k,.007f,i*3.2f-9},{.42f,.016f,3.18f},Plain,{.42f,.305f,.071f});}
 void station(T a){
 b.cube(a,{-10,13,-5},{35,26,14},Plain,{.62f,.609f,.583f});
 b.cube(a,{-10,6,2},{34.4f,10.21f,.41f},Glass,{.142f,.171f,.195f});
 b.cube(a,{0,1.73f,2.33f},{49,3.46f,.788f},Black);
 for(int i=-9;i<9;i++)b.cube(a,{i*2.73f,2,2.68f},{.341f,4,.625f},Concrete);
 b.cube(a,{13,6.47f,-2},{40,5.31f,9},Glass,{.092f,.131f,.138f});
 for(int k=0;k<=32;k++)b.cube(a,{-27+1.87f*k,6.16f,2.641f},{.113f,5.36f,.19f},Metal);
 b.cube(a,{-10,18.265f,2.16f},{26,15,.56f},Plain,{.51f,.5f,.489f});
 for(int i=-15;i<=15;i++)for(float d:{-1.f,1.f}){
 float x=i*1.23f;float length=min(21.f,(13.25f-abs(x))*2*1.4142f);
 if(length>0)b.cube(a*tr({x-10,18.26f,2.48f})*rz(45*d),{},{.038f,length,.058f},Metal);}
 for(int side:{-1,1}){
 T up=a*tr({-10+5.58f*side,18,2.57f});
 sign(up*tr({0,1.71f,0}),side<0?"ENERGY":"CALORIE",7.69f,1.69f,{.722f,.71f,.633f},{.058f,.077f,.096f});
 sign(up*tr({0,-.689f,0}),"IN",3.87f,3.47f,{.76f,.76f,.74f},{.008f,.015f,.025f});
 b.cube(up,{2.91f,-.671f,-.01f},{1.83f,3.49f,.117f},Car,{.33f,.376f,.415f});}
 for(int i=0;i<26;i++)b.cube(a,{-25.f+i*1.185f,23.44f,2.51f},{1.07f,.84f,.16f},Black);
 sign(a*tr({-9.2f,10.8f,2.63f}),"SHIBUYA STATION",15.4f,1.68f,{.614f,.605f,.568f},{.067f,.12f,.11f});
 city.tower(a*tr({-33,0,-4}),13,25,16,2,Concrete,2);
 city.tower(a*tr({27,0,-12}),13,34,15,5,Glass,2);
 sign(a*tr({22,15,-2}),"TOKYO",14,5.92f,{.5f,.017f,.044f});
 }
 void stationFront(float f){
 cam={{1,.847f,13.f},{.76f,10.91f,-25},34.571f,-.461f};
 light.sun={-.61f,.77f,-.28f};light.shadowRadius=54;light.focus={0,7,-12};light.exposure=.877f;
 plazaFloor();station(tr({-.89f,0,-32})*ry(4));
 prop.tree(tr({1.6f,0,-15})*scale(1.106f),22,2);
 people.flow(cam,tr({0,0,-3}),f,133,28,32,13);
 people.flow(cam,tr({1,0,-15})*ry(90),f,96,8,45,313);
 people.flow(cam,tr({-3,0,8})*ry(82),f,11,4,21,26);
 people.flow(cam,tr({1,0,10.037f})*ry(91),f,8,.842f,19,113);}
 void park(bool train=false){
 plazaFloor();
 T a=tr({0,0,-25});
 if(train){
 city.tower(a*tr({4,0,-6}),36,29,18,1,Concrete,2);
 city.tower(a*tr({-17,0,4})*ry(26),18,26,17,4,Glass,2);
 city.tower(a*tr({29,0,-11}),15,38,20,2,Glass,1);
 sign(a*tr({5.74f,6.31f,3.2f}),"ENERGY",4.03f,1.16f,{.71f,.702f,.673f},{.046f,.054f,.082f});
 }else{
 // The east-facing views show trees, light masonry and a taxi queue.
 T block=a*tr({6,0,-4})*ry(-9);
 b.cube(block,{0,15,0},{42,30,14},Plain,{1.68f,1.351f,1.151f});
 for(int i=-6;i<=6;i++)for(int j=0;j<5;j++){
 V p={3.11f*i,2.09f+j*3.55f,7.085f};
 b.cube(block,p,{1.8f,2.17f,.179f},Glass,{.52f,.494f,.45f});
 b.cube(block,p-Y*1.13f,{2.01f,.11f,.189f},Concrete);}
 for(int j=0;j<4;j++)prop.car(tr({j*5.f-7.36f,0,-11.73f})*ry(-3),j*3);
 for(int i=-2;i<=2;i++)prop.tree(tr({i*4.24f,0,-13.44f})*scale(.76f+.49f*noise(i+118)),310+i,1);
 }
 for(int i=-3;i<=3;i++){
 b.cube(T{},{i*3.f,.321f,-4.6f},{2.94f,.642f,1.76f},Concrete,{.39f,.403f,.362f});
 for(int j=0;j<5;j++){
 float h=.727f+.26f*noise(11*i+j);V p={i*3.f+(j-2.f)*.599f,h,-4.42f};
 b.put(b.ragged,tr(p)*sc({.526f,.339f,.641f}),Leaves,{.259f,.427f,.348f});
 b.put(prop.leaves,tr(p)*ry(j*29.f+i*21.f)*sc({.719f,.466f,.84f}),Leaves,{.44f,.574f,.586f});}
 for(float u:{-1.29f,1.29f})b.rod(T{},{i*3.f+u,.144f,-3.62f},{i*3.f+u,.882f,-3.62f},.032f,Metal);
 b.rod(T{},{i*3.f-1.45f,.881f,-3.62f},{i*3.f+1.45f,.881f,-3.62f},.025f,Metal);}
 for(float side:{-1.f,1.f}){
 T bench=tr({side*3.41f,0,-1.84f})*ry(side*-37);
 for(int j=0;j<6;j++)b.cube(bench,{0,.451f,-.18f+.076f*j},{2.07f,.047f,.067f},Plain,{.183f,.093f,.055f});
 for(int j=0;j<4;j++)b.cube(bench,{0,.596f+j*.077f,-.272f-.016f*j},{2.07f,.068f,.036f},Plain,{.182f,.093f,.052f});
 for(float k:{-1.f,1.f}){
 b.rod(bench,{k*.834f,0,-.12f},{k*.834f,.837f,-.348f},.039f,Metal);
 b.rod(bench,{k*.834f,0,.15f},{k*.834f,.437f,.19f},.039f,Metal);}}
 prop.tree(tr({3.14f,0,-1.22f})*scale(1.18f),103,2);
 prop.tree(tr({-4.1f,0,-2.34f})*scale(1.37f),113,2);
 prop.tree(tr({-7.314f,0,-10.35f})*scale(1.68f),114);
 prop.tree(tr({8.33f,0,-11.3f})*scale(1.53f),137);
 if(train)prop.bus(tr({7.44f,0,-12.1f})*ry(-6),true);}
 // Positions measured at the shoulders on a 214 px wide proxy. Convert
 // each path to metres on its own plane and keep the shoe soles planted.
 T crosswalk(float px,float z,float yaw){
 V q=cam.ray(px/214.f,.46f);
 V p=cam.eye+q*(z/dot(q,cam.forward()));p.y=0;
 return tr(p)*ry(yaw);}
 void carriage(float f){
 cam={{-1.16f,1.33f,6.9f},{.02f,1.734f,0},24.51f,1.38f};light.sun={-.31f,.83f,-.582f};
 light.focus={0,1,0};light.shadowRadius=24;light.exposure=1.26f;
 park(true);people.milling(cam,tr({0,0,-.479f}),f,24,9,4,312);
 people.person(tr({-.934f,0,2.41f})*ry(90),-3,0,0,7,1,2);
 people.person(tr({-.411f,0,2.228f})*ry(-90),41,0,0,15,4,2);
 people.person(tr({1.326f,0,2.739f})*ry(175),-1,0,0,17,4,2);
 people.flow(cam,tr({0,0,2.75f})*ry(90),f,4,.98f,19,62);
 people.person(crosswalk(112,3.75f,-141),76,f*.074f,.088f,14,-14,2);
 people.person(crosswalk(63,4.38f,-44),36,f*.054f,.02f,12,-13,2);
 people.person(crosswalk(193-(f-731)*4.62f,2.25f,-128),-10,f*.263f,1,4,-7,2);
 prop.zelkova(tr({-3.04f,0,-.882f})*rz(-18)*scale(.901f),.163f*sinf(.25f*f));}
 void monument(float f){
 if(f<858)cam={{.94f,1.2f,6.75f},{.45f,1.473f,0},34,-1.1f};
 else if(f<941){
 cam={{-.869f,1.449f,2.81f},{.268f,1.641f,.044f},30,0};
 cam.align({.094f,2.035f,.111f},.459f,.242f);
 }
 else{cam={{.071f,1.249f,.919f},{.298f,1.102f,.286f},31.16f,-4.6f};cam.align({.471f,1.072f,.361f},.748f,.578f);}
 light.sun={.58f,.76f,-.25f};light.focus={0,1,0};light.shadowRadius=f<941?9:2.4f;light.exposure=1.41f;
 if(f>=941){light.sun={.046f,.31f,-.872f};light.exposure=1.32f;}
 prop.dog(T{});park();
 if(f<941){prop.zelkova(tr({2.1f,0,-1.54f})*rz(-6),.174f*sinf(f*.16f));
 if(f>=858)prop.zelkova(tr({-.68f,0,-6.13f})*scale(.687f),.142f*cosf(f*.117f));}
 people.milling(cam,tr({0,0,-2.56f}),f,21,8,1.8f,102);
 if(f<941){
 for(int j:{-1,1})people.person(tr({1.67f*j,0,.2f})*ry(-j*26.f),j>0?16:37,f*.1f,.05f,6,sinf(f*.062f)*12,2);
 if(f<858){
 people.flow(cam,tr({0,0,2.6f})*ry(90),f,9,1.43f,16,701);
 people.milling(cam,tr({-2.34f,0,.04f}),f,8,1.1f,1.5f,31);
 people.person(crosswalk(119-(f-809)*24.41f,.697f,-104),-5,f*.324f,1,0,-5,2);}
 else{
 people.person(crosswalk(12,2.538f,48),-4,f*.021f,.011f,6,11,2);
 people.person(crosswalk(178,3.39f,-21),-7,0,.024f,2,5,2);
 people.person(crosswalk(148,3.742f,158),109,0,.02f,12,-24,2);
 people.person(crosswalk(53+(f-865)*11.29f,1.13f,121),-5,f*.31f,1,0,12,2);
 people.person(crosswalk(172-(f-893)*8.26f,1.621f,-74),-6,f*.29f,1,7,3,2);
 people.person(crosswalk(145-(f-914)*12.17f,1.08f,-131),-8,f*.305f,1,0,-14,2);}
 }else{
 people.person(crosswalk(133-(f-946)*15.16f,.434f,-107)*scale(.879f),-9,f*.287f,1,4,-3,2);
 people.person(tr({1.178f,0,-.395f})*ry(-17),15,0,.03f,-9,37,2);
 people.person(tr({.738f,0,-1.124f})*ry(-8),23,0,.011f,11,17,2);
 b.cube(T{},{.58f,.818f,-.439f},{1.84f,.682f,.391f},Metal,{.187f,.196f,.184f});}
 }
 void canClose(float f){
 cam={{.018f,.2431f,.193f},{0,.127f,0},21.54f,-.21f};
 cam.shiftY=-.119f;
 light.focus={0,.066f,0};light.shadowRadius=.482f;light.sun={-.432f,.541f,-.756f};light.exposure=1.174f;
 auto atHeight=[&](float x,float y,float h){
 V v=cam.ray(x/224.f,y/126.f);
 return cam.eye+v*((h-cam.eye.y)/v.y);};
 auto pin=[&](float x,float y,float depth){
 V v=cam.ray(x/224.f,y/126.f);
 return cam.eye+v*(depth/dot(v,cam.forward()));};
 V target=path(f,{{1035,{112,49,.2261f}},{1048,{112,49,.2261f}},{1057,{112.74f,47.9f,.225f}},{1064,{111.84f,49.17f,.226f}},{1069,{117,48,.227f}},{1071,{133,40,.228f}},{1073,{145,36,.23f}},{1075,{156,32,.23f}},{1077,{172,30,.24f}},{1079,{197,29,.259f}},{1081,{222,63,.274f}},{1082,{216,126,.304f}}});
 float tremor=s(1048,1057,f)*s(1071,1067,f);
 target=target+V{.58f*cosf(f*2.4f),.76f*sinf(f*3.85f),.0002f*sinf(f)}*tremor;
 V angles=path(f,{{1035,{-12,0,0}},{1069,{-11,-1.4f,-1}},{1072,{-7,-6,-8}},{1077,{5,-19,-22}},{1079,{17,-27,-26}},{1081,{35,-49,-28}},{1082,{61,-71,-41}},{1084,{106,-119,-61}},{1089,{129,-214,-79}}});
 T turn=rz(angles.z+1.18f*tremor*sinf(4.5f*f))*rx(angles.y)*ry(angles.x);
 V center=pin(target.x,target.y,target.z)-turn.rot(Y*.127f);
 V base=path(f,{{1077,{96,169,.177f}},{1079,{112,142,.174f}},{1080,{129,118,.168f}},{1081,{145,107,.161f}},{1082,{156,115,.162f}},{1083,{166,145,.164f}},{1085,{182,221,.177f}},{1092,{213,557,.227f}}});
 center=mix(center,pin(base.x,base.y,base.z),s(1079.1f,1082.3f,f));
 center.y-=.079f*powf(max(0.f,f-1082.14f),2);
 prop.soda(tr(center)*turn);
 V a=atHeight(0,3,0),q=atHeight(110,126,0);
 V along=unit(q-a),normal=unit(cross(along,Y));
 if(normal.x<0)normal=-normal;
 b.cube(T{normal,Y,along,(a+q)*.5f-normal*.41f},{0,-.114f,0},{.82f,.228f,1.281f},Stone,{1.224f,1.218f,1.21f});
 b.cube(tr({0,-1.108f,-1})*ry(-23),{},{7,.21f,7},Paver);
 // Feet and shadows on the lower brick paving.
 V nearFoot=atHeight(202,122,-1.003f),farFoot=atHeight(93,14,-1.003f);
 people.person(tr(nearFoot+X*.105f)*ry(-66),145,f*.21f,.019f,7,17,1);
 for(float x:{-.079f,.079f}){
 V p=farFoot+V{x,.053f,0};
 b.oval(tr(p),{},{.062f,.054f,.117f},Fabric,{.318f,.19f,.163f});
 b.rod(tr(p),{0,0,-.041f},{0,.536f,-.107f},.051f,Fabric,{.018f,.026f,.039f});}
 b.oval(tr(nearFoot)*ry(-67),{0,.059f,0},{.068f,.042f,.148f},Fabric,{.183f,.111f,.061f});
 }
 void pigeons(float f){
 float u=(f-1092)/24.f;
 cam={{0,1,0},{0,15,-16},41,-7};
 light.sun={.62f,.75f,.3f};light.shadowRadius=65;light.exposure=1.135f;
 // Off-centre advertising towers remain fixed in world space when orbiting.
 auto tower=[&](float px,float py,float d,float w,float a,int style){
 V p=cam.eye+cam.ray(px/248.f,py/139.f)*d;
 T top=tr(p)*ry(a);
 b.cube(top,{0,-21,-w*.48f},{w,42,w},Glass,{.54f,.51f,.494f});
 b.cube(top,{0,-.49f,0},{w,.98f,.084f},Metal,{.231f,.264f,.311f});
 for(int j=-2;j<=2;j++)b.rod(top,{w*.196f*j,-.2f,-.16f},{w*.192f*j,1.15f,-.18f},.041f,Metal);
 if(style==0){
 sign(top*tr({0,-2,.512f}),"DISCOVER",w,4,{.021f,.054f,.18f});
 sign(top*tr({0,-6.34f,.52f}),"PROMISE",w,4.03f,{.024f,.143f,.042f});
 }else if(style==1)sign(top*tr({0,-2,.551f}),"UC",w,4.4f,{.021f,.035f,.124f});
 else{sign(top*tr({0,-3,.412f}),"NEWS",w,6.53f,{.494f,.557f,.666f},{.039f,.041f,.097f});
 for(int j=0;j<7;j++)b.cube(top*tr({1.531f-j*.41f,-3.58f-j*.382f,.579f})*rz(-42),{},{.691f,.379f,.051f},SignPaint,{.414f,.025f,.042f});}};
 tower(202,78,49,10.8f,-26,0);tower(119,118,57,7.79f,-19,1);tower(157,112,53,12.79f,-21,2);
 for(int i=0;i<73;i++){
 float delay=.428f+.871f*noise(17*i+1);
 float t=u-delay;
 float z=5.11f+10.81f*noise(i+6);
 float v0=3.83f+4.29f*noise(i*29+4);
 V p={(noise(7*i+2)-.5f)*z*1.675f+2.91f-(1.81f+noise(i)*2.14f)*t,
 1.19f+.272f*z+v0*t-.727f*t*t,-z+1.31f*t};
 if(t<-.169f)continue;
 float phase=f*(1.18f+.291f*noise(3*i))+4*i;
 p.y+=.088f*sinf(phase-.72f)+.221f*sinf(2.57f*t+i);
 prop.bird(tr(p)*ry(-54+noise(i*5)*71+13*sinf(i+t*1.55f))*rx(-29+sin(f*.16f+i)*17)*rz(17*cosf(3*t+i))*scale(.976f+noise(2*i+13)*.719f),phase);
 }
 }
 // Joint, rather than camera-only, solve for the upward pan. Observations
 // of an occluded point supply a soft prior, not a measured depth.
 void panBeast(T root,float f,float mouth,float twist,float strike){
 using P=LensSolver::P;
 P x{};
 auto pose=[&](const P&p){
 return tr({p[0]*13.1f,p[1]*5.4f,p[2]*12.8f})*root*ry(p[3]*29)*rz(p[4]*19);};
 if(f>1491){
 Camera c=cam;LightState l=light;fine.lens(c,l);
 V d=shakeResidual(f);c.shiftX+=d.x;c.shiftY+=d.y;
 V horn=path(f,{{1494,{116,-59}},{1507,{153,-40}},{1516,{158,-14}},{1525,{148,-38}},{1534,{150,-26}},{1542,{116,-10}},{1552,{51,-13}},{1562,{11,11}},{1572,{13,2}},{1582,{16,-2}},{1592,{108,-11}},{1602,{175,25}},{1612,{152,20}},{1622,{121,15}},{1632,{59,36}},{1642,{39,36}},{1652,{74,6}},{1662,{103,-18}},{1670,{148,-34}}});
 V lips=path(f,{{1494,{158,62}},{1507,{162,40}},{1516,{155,43}},{1525,{141,27}},{1534,{158,31}},{1542,{139,66}},{1552,{94,59}},{1562,{89,68}},{1572,{101,75}},{1582,{93,51}},{1592,{119,49}},{1602,{148,72}},{1612,{140,74}},{1622,{125,66}},{1632,{115,73}},{1642,{99,77}},{1652,{119,71}},{1662,{131,59}},{1670,{151,31}}});
 V shoulder=path(f,{{1500,{238,68}},{1532,{215,106}},{1555,{189,107}},{1575,{182,98}},{1592,{179,88}},{1610,{209,125}},{1625,{190,124}},{1642,{193,113}},{1668,{184,91}}});
 auto residual=[&](const P&p){
 LensSolver::Error e{};
 T body=Beast::spinePose(pose(p),f,twist);
 T neck=Beast::neckPose(body,f,twist,p[5]*41,mouth,p[6]*31,0);
 T skull=Beast::skullPose(neck,mouth);
 auto mark=[&](int i,V a,V target,float weight){
 V q=c.project(a);
 e[i]=(q.x-target.x/276)*weight*1.7778f;
 e[i+1]=(q.y-target.y/155)*weight;};
 mark(0,Beast::hornPose(skull)({0,11.6f,-4.18f}),horn,.78f);
 mark(2,skull({0,-.88f,12.81f}),lips,.654f);
 mark(4,body({11.9f,4.33f,1.51f}),shoulder,.424f);
 float penalty[]={.038f,.057f,.044f,.042f,.064f,.029f,.038f};
 for(int i=0;i<7;i++)e[6+i]=penalty[i]*p[i];
 return e;};
 x=LensSolver::minimise(residual,s(1491,1509,f));
 }
 beast.draw(b,pose(x),mouth,twist,f,strike,0,.47f,x[6]*31,x[5]*41);
 }
 void disaster(float f){
 float turn=s(1214,1236,f),fear=s(1270,1326,f),up=s(1353,1423,f),breach=s(1314,1420,f),rise=s(1384,1516,f);
 float look=s(1170,1203,f);
 float tremor=.002f+.031f*bell((f-1224)/5.5f)+.035f*bell((f-1375)/18.f)+.016f*breach;
 float drift=sin(f*.12f);
 cam.eye=path(f,{{1161,{.43f,1.32f,3.47f}},{1211,{.28f,1.31f,3.62f}},{1235,{.08f,1.47f,3.15f}},{1308,{-.3f,1.332f,3.12f}},{1362,{-1.51f,1.28f,2.69f}},{1381,{-1.36f,.74f,2.1f}},{1451,{0,1.06f,2.47f}},{1559,{1.2f,1.83f,3}},{1670,{2,1.55f,3.6f}}});
 float pitch=path(f,{{1161,{3}},{1212,{3.8f}},{1226,{19}},{1240,{1}},{1294,{3}},{1364,{7}},{1379,{6}},{1400,{7}},{1418,{8}},{1440,{10}},{1464,{28}},{1484,{33}},{1564,{31}},{1654,{37}}}).x;
 cam.eye.x-=.286f*(1-turn);pitch+=1.94f*(1-turn)+2.9f*s(1227,1248,f)+6.56f*s(1353,1398,f)-9.46f*s(1444,1464,f);
 cam.target=cam.eye+ry(180*turn+(1-turn)*4+drift*breach*2).rot(rx(pitch).rot(-Z));
 cam.fov=path(f,{{1161,{23}},{1218,{23}},{1226,{45}},{1244,{29}},{1346,{34}},{1378,{39}},{1417,{38}},{1441,{28}},{1521,{49}},{1642,{42}}}).x;
 cam.roll=2.51f+2.3f*turn+11*bell((f-1417)/11.f)+tremor*112*drift;
 cam.shiftX=tremor*.46f*sinf(.972f*f);cam.shiftY=tremor*.46f*cosf(.752f*f);
 light.focus={0,2+up*20,4+up*31};light.shadowRadius=22+up*61;light.sun={-.47f,.75f,.32f};light.exposure=1-.26f*breach;
 light.fog=.0064f;
 light.sun=mix(light.sun,{.133f,.692f,.901f},turn*s(1464,1418,f));
 plazaFloor();
 {
 city.tower(tr({-8,0,-16})*ry(9),14,24,8,2,Glass,2);
 T store=tr({7.71f,0,-12.7f})*ry(-31);
 city.tower(store,16.9f,22,8,4,Concrete,2);
 b.cube(store,{0,2.14f,4.17f},{16.8f,4.35f,.4f},Glass,{.23f,.24f,.235f});
 b.cube(store,{0,4.02f,4.32f},{17.1f,.483f,1.72f},Plain,{.72f,.674f,.669f});
 for(int j=-6;j<7;j++)b.cube(store,{1.27f*j,2.04f,4.48f},{.134f,4.1f,.21f},Metal);
 b.cube(store,{0,3.91f,5.13f},{17.1f,.123f,.32f},Plain,{.029f,.16f,.112f});
 people.person(tr({-.213f,0,.216f})*ry(95),-1,f*.12f,.032f,17-14*look,look*47,2);
 people.person(tr({.522f,0,.12f})*ry(-62),-2,f*.08f,.046f,6-24*look,look*73,2);
 people.flow(cam,tr({0,0,-2.13f})*ry(90),f,22,2.51f,13,93);
 people.person(tr({-.84f,0,.02f})*ry(25),57,f*.08f,.12f,-14*look,36,2);}
 {
 // Reverse angle across the station forecourt. The cylindrical frontage is
 // segmented so that its individual floors can topple into the street.
 city.tower(tr({-29,0,23})*ry(103),13,22,9,5,Glass,2);
 city.tower(tr({31,0,37})*ry(-79),15,25,8,7,Concrete,2);
 {
 float hide=s(1276,1343,f);
 float hold=s(1271,1312,f);
 float step=s(1241,1309,f);
 T h=tr({-.437f+.078f*step-.784f*hide-3.12f*s(1323,1367,f),0,4.694f-.627f*step+.114f*hide});
 people.person(h*tr({-.145f,.018f,0})*ry(31+21*fear),-1,f*.32f,.04f+.27f*fear,-14,1,2,hold,.38f*fear);
 people.person(h*tr({.126f,0,-.179f})*ry(-19),-2,f*.32f,.02f+.36f*fear,-7,14,2,0,.42f*fear);
 people.flee(cam,f);
 prop.dog(tr({1.66f,0,7.53f})*ry(166),false);
 }
 float shove=s(1370,1449,f);
 prop.zelkova(tr({3.02f+.92f*s(1460,1490,f),0,10.91f})*rz(3+9*bell((f-1449)/17)-44*s(1449,1490,f)+shove*2.06f*sinf(f*.193f))*sc({1.034f,1.164f,1.091f}),.167f*drift+.747f*shove*sinf(f*.254f));
 prop.tree(tr({-7.51f,0,15.33f})*rz(8*breach)*scale(1.04f),261,1);
 for(int j=0;j<3;j++){
 T mast=tr({-5.46f+j*6.52f,0,14.9f+j*9.18f})*ry(185);
 b.rod(mast,{},{0,4.43f,0},.051f,Metal);
 b.rod(mast,{0,4.34f,0},{-.69f,4.6f,0},.032f,Metal);
 b.blob(mast,{-.72f,4.58f,0},{.216f,.095f,.123f},Metal);}
 city.tower(tr({-34,0,57})*ry(183),16,15,22,4,Concrete,3);
 city.tower(tr({31,0,61})*ry(162),17,13,19,4,Concrete,3);
 T signs=tr({6.7f,0,52})*ry(167)*scale(.371f);
 b.put(b.block,signs*tr({0,12,0})*sc({6.45f,12,5}),Wall);
 sign(signs*tr({0,27,5}),"BANDAI",10.22f,3.73f,{.022f,.06f,.26f});
 sign(signs*tr({0,23,5}),"SHIBUYA",10.22f,3.22f,{.024f,.226f,.052f});
 sign(signs*tr({0,15,5}),"VISION",10.22f,5.97f,{.069f,.12f,.243f});
 city.skyline({0,-58,0},169,19);
 for(int j=0;j<12;j++){
 float collapse=s(1317+(11-j)*3,1410+(11-j)*2,f);
 float a=collapse*(noise(j*4+1)-.5f)*87;
 float y=.59f+j*1.23f;
 T fl=tr({-5+collapse*6*(noise(3*j+17)-.5f),y*(1-.8f*collapse)+noise(2*j)*collapse*6,49-collapse*11*noise(j+137)})*rz(a)*rx(collapse*32);
 b.put(b.block,fl*sc({7.23f,.603f,5.48f}),Wall,{.306f,.358f,.4f});
 b.put(b.block,fl*tr(Y*.586f)*sc({7.37f,.057f,5.58f}),Metal);
 for(int k=-18;k<=18;k++){
 float v=k*PI/38;
 b.cube(fl,{7.31f*sinf(v),0,-5.54f*cosf(v)},{.066f,1.272f,.075f},Metal);}
 if(j>=4&&j<=6)b.cube(fl,{0,0,-5.59f},{6.1f,1.21f,.081f},Car,{.138f,.058f,.263f});
 }
 if(f>1295){
 float yaw=179+20*sinf(f*.048f)-39*bell((f-1475)/22);
 T root=tr({1+2*sinf(f*.048f),path(f,{{1344,{-45}},{1394,{-19}},{1420,{-8}},{1497,{0}}}).x,76-9*s(1457,1620,f)})*ry(yaw)*rx(15-22*rise+4*drift)*scale(1.16f);
 panBeast(root,f,.19f+.63f*rise+.14f*drift-.293f*bell((f-1487)/21)-.211f*s(1491,1512,f)*s(1598,1583,f),13*sinf(f*.047f),.21f*rise);
 float zoom=s(1456,1472,f)*s(1507,1486,f);
 if(f>=1410){
 if(f<1460){
 V d=unit(path(f,{{1430,{.74f,-.91f,-.52f}},{1473,{.6f,-.77f,-.6f}},{1486,{.08f,-1,-.96f}},{1504,{-.67f,-.53f,-.71f}},{1531,{-.88f,-.66f,-.36f}},{1568,{.72f,-.89f,-.34f}},{1586,{1,-.16f,.36f}}}));
 float bank=12+16*sinf(f*.118f);
 V center=beast.bite+d*5.61f;
 prop.rail(center,d,bank);
 V trailing=unit(d+V{.024f,-.38f,.251f});
 prop.rail(center+d*9.14f+trailing*8.93f,trailing,bank+13);
 }
 if(zoom>0){
 V old=cam.forward();float focusDist=len(cam.target-cam.eye);
 cam.eye=mix(cam.eye,beast.bite+V{-1.42f,-7.54f,-23.266f},zoom);
 V look=unit(beast.bite-cam.eye+Y*1.288f);
 cam.target=cam.eye+unit(mix(old,look,zoom))*mix(focusDist,21,zoom);
 cam.fov=mix(cam.fov,30.62f,zoom);
 cam.roll+=-12*zoom;
 light.focus=mix(light.focus,beast.bite,zoom);light.shadowRadius=mix(light.shadowRadius,27.f,zoom);}
 }
 for(int j=0;j<8;j++){
 float st=1320+37.f*j;
 fx.burst(f,st,{0,11+14*rise,34},{16,12,8},24,375,false,.348f);
 if(j%2==0)fx.burst(f,st,{0,12,34},{17,12,6},16,479,true,.437f);}
 fx.dust(f,{0,5,34},{22,9,12},27,.68f*breach*(1-.858f*zoom),116,{.103f,.107f,.109f});
 fx.dust(f,{0,13,43},{21,11,10},22,.357f*breach*(1-.79f*zoom),139,{.112f,.106f,.092f});
 fx.dust(f,{4,31,60},{24,13,14},17,.21f*breach*(1-.82f*zoom),163,{.146f,.141f,.132f});
 if(f>1518){
 for(int i=0;i<4;i++)fx.burst(f,1518+28*i,{2,23,31},{22,19,12},18,393,false,.143f);
 fx.dust(f,{0,23,41},{18,13,13},19,.28f*s(1518,1563,f),439,{.196f,.182f,.178f});}
 T pole=tr({-6,2+rise*18,24})*rz(4+84*s(1434,1539,f))*ry(166);
 if(f<1516)prop.pole(pole*tr({0,-21*s(1458,1516,f),0}));
 if(f>=1352){
 for(int i=0;i<7;i++){
 fx.burst(f,1356+i*13.17f,{2,8,24},{9,5,4},16,192,true);
 if(i%2==0)fx.burst(f,1352+i*14.9f,{1,6,27},{7,4,5},13,186);}
 fx.dust(f,{1,4,23},{12,10,5},16,.463f*s(1356,1406,f)*s(1492,1459,f),225,{.091f,.075f,.064f});}
 }}
 }
 void run(float f){
 if(f<325)intro(f);else if(f<359)lights(f);else if(f<462)scramble(f);else if(f<584)overhead(f);
 else if(f<697)stationFront(f);else if(f<804)carriage(f);else if(f<1035)monument(f);else if(f<1092)canClose(f);else if(f<1161)pigeons(f);else disaster(f);
 }
};