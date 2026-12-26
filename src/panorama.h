#pragma once
#include "city.h"
#include "lettering.h"
#include "timeline.h"

// Metric rooftop set. The path of the near left jamb and two fixed remote
// towers determine a dolly plus lens shift. No part of this set follows the
// viewing camera, so the user can orbit or zoom after the solve.
struct AerialSet {
 Batch& b;
 District& city;
 Lettering& pen;
 static constexpr float focal=656.f;
 static V position(float u,float v,float depth){
 return {(u-288)*depth/focal,42+(104-v)*depth/focal,121-depth};}
 static float travel(float f){
 if(f>=1817)return path(f,{{1808,{-.064f}},{1817,{0}},{1832,{.156f}},{1850,{.337f}},{1875,{.57f}},{1890,{.699f}},{1912,{.847f}},{1932,{.934f}},{1950,{1}}}).x;
 float edge=path(f,{{1745,{63}},{1755,{71}},{1765,{85}},{1775,{112}},{1785,{151}},{1800,{301}},{1812,{505}},{1817,{608}}}).x;
 float x=0;
 for(int j=0;j<7;j++){
 float d=4.5f-18*x,k=2.19512f+18.35f*x;
 float error=288.f-143.f*x+656.f*k/d-edge;
 x-=error/(-143.f+656.f*(18.35f*d+18*k)/(d*d));}
 return x;
 }
 void lens(Camera&c,float f)const{
 float u=travel(f);
 c.eye={-18.35f*u,42,121-18*u};c.target=c.eye-Z*120;
 c.fov=2*atanf(162/focal)/rad;
 c.shiftX=-143*u/576.f;
 c.shiftY=(104-27*u-162)/324.f;
 }
 void officeWall(){
 T base=tr({2.19512f,0,116.5f})*ry(-18);
 b.cube(base,{13,39,-.608f},{26,39,.427f},Glass,{.029f,.024f,.018f});
 for(int j=0;j<=13;j++){
 T a=base*tr({.143f+1.956f*j,0,0});
 b.cube(a,{0,39,-.195f},{.271f,26,.39f},Plain,{.126f,.103f,.089f});
 b.cube(a,{.166f,39,-.259f},{.084f,26,.182f},Metal,{.174f,.166f,.187f});
 for(int k=-5;k<=6;k++){
 T p=a*tr({.972f,41.14f+k*1.785f,-.297f});
 b.cube(p,{0,0,0},{1.761f,.407f,.187f},Plain,{.172f,.158f,.177f});
 b.cube(p,{0,.451f,.057f},{1.821f,.024f,.045f},Metal,{.128f,.128f,.143f});
 for(int n=-1;n<=1;n++)b.cube(p,{n*.493f,.91f,-.031f},{.033f,1.421f,.079f},Black);
 if(noise(j*141+k+13)<.44f)b.cube(p,{-.521f,.412f,.027f},{.465f,.391f,.185f},Plain,{.204f,.202f,.229f});
 }}
 }
 void sign(T t,float w,float h,const string&label,V back,V color){
 b.cube(t,{0,0,-.171f},{w,h,.342f},SignPaint,back);
 if(!label.empty())pen.print(t*tr(Z*.036f),label,w*.839f,1.09f,SignPaint,color);}
 // Hand-specified pen strokes in a ten by ten character cell. Each glyph
 // lies on its own tangent plane on the rounded lintel, not a screen quad.
 void brush(T t,const char*marks,V color,float r=.91f){
 V a{};bool lift=true;
 while(marks[0]&&marks[1]){
 if(*marks=='/'){marks++;lift=true;continue;}
 float x=float(*marks++-'0')-4.5f;float y=4.5f-float(*marks++-'0');V q{x,y,0};
 if(!lift&&len(a-q)>.01f){
 T g=t*axis(a,q);
 b.cube(g,{0,.5f*len(a-q),0},{r,len(a-q)+r*.643f,r*.241f},SignPaint,color);}
 a=q;lift=false;
 }}
 void rounded(){
 V white={.901f,.856f,.869f},blue={.024f,.033f,.072f};
 V pin=position(355,186,81);
 T mid=tr(pin-Z*8.46f)*ry(-8);
 T root=mid;root.o.y=0;
 b.cube(root,{0,15,-1},{12.4f,30,12},Glass,{.154f,.24f,.21f});
 const char* gr[]={"0080/1347/633635/418121049494/4477570939","3090/0331020379/7294763179","4181/026227/4273764938","110284/9182/314448","21816807/5498","110928/5705486881","2292643917/7409","217187/417438","1393/64466839","3456/5375/937748","1233/1536/831729/6072/8092"};
 for(int j=-15;j<=15;j++){
 float a=j*5.53f;
 T t=root*ry(a)*tr(Z*8.37f);
 float y=pin.y;
 b.cube(t,{0,y*.49f,0},{.822f,y*.971f,.31f},Glass,{.203f,.294f,.252f});
 b.cube(t,{0,y,.112f},{.831f,2.97f,.242f},SignPaint,white);
 b.cube(t,{-.396f,y*.481f,.152f},{.076f,y*.928f,.068f},Metal,{.362f,.333f,.289f});
 for(float h:{-1.536f,1.56f})b.cube(t,{0,y+h,.141f},{.881f,.115f,.187f},Metal);
 for(int z=0;z<9;z++)b.cube(t,{0,y-1.99f-1.432f*z,.194f},{.84f,.081f,.082f},Metal,{.47f,.401f,.334f});
 }
 for(int j=0;j<11;j++){
 T t=mid*ry((j-4.3f)*6.07f)*tr({0,.06f,8.626f});
 brush(t*scale(.0751f),gr[j],blue,1.13f);}
 for(int j=0;j<3;j++){
 T t=mid*ry(-41+j*15.f)*tr({0,-.921f,8.629f});
 pen.print(t,"COLLEGE",1.74f,1.09f,SignPaint,blue);}
 T crest=mid*ry(58)*tr({0,.531f,8.61f});
 b.cube(crest,{},{.753f,.724f,.036f},SignPaint,{.572f,.072f,.064f});
 pen.print(crest*tr({0,-.737f,0}),"DESIGN",1.467f,1,SignPaint,blue);
 for(int j=0;j<5;j++){
 b.cube(root,{2.f*j-4,pin.y+1.6f,2.7f},{1.72f,.747f,1.82f},Metal);
 b.cube(root,{2.f*j-4,pin.y+2,2.7f},{1.464f,.056f,1.51f},Black);}
 T side=mid*tr({6.7f,-3.31f,6.07f})*ry(-13);
 sign(side,2.79f,10.18f,"",blue,white);
 const char* name[]={"1171171711/1474/4047/0998/9098","1080881810/117087/336334/0363/1559/1161","1121/0383/1509116818/517989/6696/627834/4161","2090/1345/7118/0363/1494/5689/446544","0012/5080/6118/2462/7091/247442/4699"};
 for(int j=0;j<5;j++)brush(side*tr({0,3.89f-1.53f*j,.073f})*scale(.143f),name[j],white,.825f);
 pen.print(side*tr({0,-4.112f,.032f}),"NOMURA",2.283f,.981f,SignPaint,white);
 T left=mid*tr({-6.36f,-2.564f,5.943f})*ry(-54);
 sign(left,5.6f,6.8f,"VISION",{.014f,.048f,.187f},white);
 }
 void skyline(){
 // Front elevation measurements at frame 1817 in the reference camera.
 auto tower=[&](float px,float py,float d,float w,float depth,float angle,int seed,int mat,int quality){
 V p=position(px,py,d);T t=tr({p.x,0,p.z-depth*.5f})*ry(angle);
 city.tower(t,w,p.y,depth,seed,mat,min(2,quality));
 return t*tr({0,p.y,0});};
 for(int j=0;j<49;j++){
 float u=-148+22.016f*j;
 float d=281+49*noise(47*j+112);
 tower(u,79+noise(8*j+24)*32,d,7.49f+5.14f*noise(j*57),17,-15+j%3*11,25+j,j%3?Concrete:Glass,0);}
 for(int j=0;j<45;j++){
 float u=-139+21.17f*j;
 float d=183+32*noise(274*j+1);
 tower(u,101.f+33.5f*noise(133*j+42),d,9.4f,12,18,j+63,j%7?Concrete:Glass,1);}
 tower(194,92,260,4.2f,7,22,19,Concrete,2);
 tower(227,76,234,6.6f,8,21,12,Concrete,2);
 tower(262,67,245,5.4f,7,21,47,Concrete,2);
 tower(308,51,248,15.7f,13,3,42,Glass,2);
 auto a=tower(98,-9,154,17.7f,15,1,18,Concrete,3);
 b.cube(a,{3.05f,-23,7.629f},{8.33f,45,.623f},Glass,{.318f,.31f,.33f});
 b.cube(a,{0,-29,0},{20.5f,22,17.1f},Concrete,{.291f,.261f,.245f});
 auto big=tower(443,33,147,16.9f,15,-28,26,Glass,2);
 T p=big*tr({-5.33f,0,6.53f});
 b.cube(p,{0,-16,0},{7.76f,35,6.19f},OfficeFront,{.208f,.28f,.33f});
 for(int j=0;j<4;j++)b.cube(p,{-3.41f+j*2.24f,-16,3.149f},{.25f,35,.18f},Metal);
 b.rod(p,{0,0,0},{0,8.5f,0},.048f,Metal);
 for(int j=0;j<16;j++){
 float u=-83+44.3f*j;
 float d=113+17*noise(631+j);
 if(u>165&&u<252||u>334&&u<501)continue;
 T a=tower(u,152+noise(j*5+19)*54,d,11.4f,13,14.f-9.f*(j%4),53+j,j%3?Concrete:Glass,2);
 b.cube(a,{0,.51f,1.16f},{8,.913f,2.41f},Metal,{.59f,.59f,.58f});
 }
 for(int j=0;j<13;j++){
 float u=23.f+54.f*j;
 if(u>126&&u<258||u>302&&u<427)continue;
 T a=tower(u,197+noise(77+j)*43,91+j%2*8,9.56f,14,8*j%28-16,12+j,Concrete,2);}
 tower(3,187,77,7.5f,11,19,8,Concrete,2);
 tower(60,187,79,9.82f,13,-17,2,Glass,2);
 tower(478,218,99,17.67f,14,23,3,Concrete,3);
 tower(217,254,58,5.84f,7,24,1,Concrete,2);
 tower(133,268,59,6.69f,7,19,7,Concrete,3);
 tower(320,287,52,14.34f,8,-29,9,Glass,3);
 tower(392,274,48,7.11f,7,28,18,Concrete,3);
 tower(536,291,69,10.91f,9,12,15,Glass,2);
 tower(272,181,109,12.74f,14,-31,2,Concrete,2);
 for(int j=0;j<4;j++){
 V q=position(144+43*j,146-2*j,139+6*j);
 T t=tr(q)*ry(j==3?17:-5);
 sign(t,5.07f,3.48f,j==0?"HIS":j==3?"UC":"O",{.045f,.072f,.126f},{.884f,.872f,.831f});
 for(float side:{-1.f,1.f})b.rod(t,{side*2,-8,-.161f},{side*2,2,-.161f},.056f,Metal);}
 T s=tr(position(137,222,85))*ry(15);
 sign(s,2.1f,6.67f,"",{.284f,.013f,.011f},{});
 for(int j=0;j<4;j++)pen.print(s*tr({0,2.2f-j*1.41f,.046f}),string(1,"CITY"[j]),1.066f,1,SignPaint,{.862f,.869f,.851f});
 rounded();
 }
};
