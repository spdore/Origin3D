#pragma once
#include "city.h"
#include "props.h"
// A set built on a street-level coordinate system with the intersection at zero.
struct Crossing {
 Batch&b;District&city;Props&prop;Lettering&pen;
 void ink(T t,string word,float width,V col,float weight=1.07f){
 pen.print(t,word,width,weight,Line,col);}
 void front(T t){
 // The curved chamfers of the Q-front facade surround a flat LED module.
 V pearl={.612f,.671f,.673f};
 b.cube(t,{0,22.48f,-4},{25.74f,44.96f,15.68f},Plain,{.034f,.041f,.043f});
 b.cube(t,{0,23,6.57f},{18.12f,46.f,10.1f},Curtain,{.126f,.202f,.199f},.231f);
 b.cube(t,{0,24.38f,11.918f},{15.922f,11.558f,.13f},Display);
 auto strips=[&](V a,V z,int n){
 V d=z-a;float length=len(d);T plane=t*tr((a+z)*.5f)*ry(atan2f(-d.z,d.x)/rad);
 b.cube(plane,{0,22.51f,-.481f},{length,45.02f,.821f},OfficeFront,pearl,float(n));
 for(int i=0;i<=n;i++){
 float p=(float(i)/n-.5f)*length;
 float w=i==0||i==n?.169f:.043f;
 if(i==0||i==n)b.cube(plane,{p,22.93f,0},{w,45.83f,.224f},Alloy,pearl*.76f);
 if(i%3==0)b.cube(plane,{p,40.81f,.157f},{.103f,9.826f,.363f},Alloy,pearl);}
 for(int j=0;j<17;j++){
 float y=1.19f+2.653f*j;
 bool strap=j==0||j==2||j==3||j==4||j==13||j==16;
 b.cube(plane,{0,y,.072f},{length+.042f,strap?.253f:.039f,.082f},strap?Alloy:Metal,pearl);
 }
 for(float h:{9.75f,11.98f,35.81f,36.68f,45.42f,46.046f}){
 b.cube(plane,{0,h,-.092f},{length+.09f,.221f,.649f},Alloy,pearl);}
 };
 strips({-9,0,12},{9,0,12},22);
 for(int side:{-1,1}){
 T flank=t*tr({13.19f*side,21.98f,-3.37f});
 b.cube(flank,{},{.46f,43.96f,14.79f},Plain,{.45f,.492f,.486f});
 V prev={9.f*side,0,12};
 for(int j=1;j<=7;j++){
 float angle=1.571f*j/7;
 V q={side*(9.f+4.28f*sinf(angle)),0,2.35f+9.65f*cosf(angle)};
 if(side>0)strips(prev,q,1);else strips(q,prev,1);prev=q;}
 b.cube(t,{side*9.06f,25,12.04f},{.261f,39.84f,.711f},Alloy,pearl);
 b.cube(t,{side*10.57f,4.74f,10.42f},{.481f,9.48f,.845f},Plain,pearl);}
 for(int i=-10;i<=10;i++){
 float k=i*.843f;
 for(int side:{-1,1})
 b.cube(t*tr({k,41.262f,12.167f})*rz(side*8.69f),{},{.112f,9.41f,.141f},Alloy,pearl*1.21f);}
 b.cube(t,{0,7.763f,12.183f},{17.936f,2.421f,.186f},Plain,{.931f,.842f,.689f});
 ink(t*tr({0,7.71f,12.295f}),"STARBUCKS COFFEE",15.94f,{.025f,.064f,.058f},1.697f);
 b.cube(t,{0,3.902f,12.123f},{17.951f,3.12f,.234f},Plain,{.059f,.063f,.061f});
 ink(t*tr({0,3.931f,12.284f}),"TSUTAYA",11.32f,{.84f,.829f,.808f},1.67f);
 for(int i=-4;i<=4;i++)b.cube(t,{2.192f*i,4.35f,12.324f},{.16f,8.7f,.18f},Alloy,pearl);
 for(int i=-2;i<=2;i++)b.cube(t,{3.151f*i,45.64f,2.574f},{2.54f,1.176f,2.25f},Metal);
 }
 void west(T t){
 b.put(b.block,t*tr({0,10.88f,0})*sc({4.28f,10.88f,5.47f}),Wall,{.18f,.21f,.239f});
 for(int i=0;i<3;i++){
 float y=25.864f-i*2.36f;
 b.cube(t,{0,y,3.51f},{6.11f,2.197f,.146f},SignPaint,i==0?V{.012f,.041f,.191f}:i==1?V{.016f,.173f,.068f}:V{.106f,.119f,.108f});
 for(float x:{-2.83f,2.83f})b.cube(t,{x,y,3.41f},{.13f,2.354f,.128f},Metal);
 ink(t*tr({0,y,3.602f}),i==0?"HISAMITSU":i==1?"SALONPAS":"24H",5.48f,{.639f,.733f,.75f},1.336f);}
 for(int j=0;j<2;j++){
 T led=t*tr({0,15.46f-6.59f*j,5.46f});
 b.cube(led,{},{7.52f,6.041f,.175f},SignPaint,j?V{.008f,.011f,.023f}:V{.024f,.069f,.166f});
 ink(led*tr({0,.5f,.101f}),j?"VISION":"DHC",j?5.52f:4.62f,j?V{.196f,.145f,.193f}:V{.017f,.034f,.048f});
 for(int i=-3;i<=3;i++)b.cube(led,{float(i),3.26f,.327f},{.318f,.164f,.44f},Black);}
 city.tower(t*tr({-8.17f,0,-2})*ry(23),8,15.78f,13,5,Concrete,2);
 city.board(t*rz(90),{9.4f,6.82f,5.83f},15.4f,2.59f,1);
 }
 void east(T a){
 b.put(b.block,a*tr({0,11.7f,0})*sc({3.42f,11.7f,3.75f}),Plain,{.571f,.529f,.511f});
 for(float y:{5.f,11.f,16.6f,20.8f,22.6f,23.48f})b.put(b.block,a*tr(Y*y)*sc({3.57f,.101f,3.91f}),Metal);
 T sign=a*tr({0,15.917f,3.789f});
 b.cube(sign,{},{4.33f,8.74f,.094f},Plain,{1.095f,1.015f,.98f});
 for(int j=0;j<5;j++)ink(sign*tr({0,3.215f-1.639f*j,.069f}),j==1?"NEW":j==4?"100":"DHC",3.737f,{.033f,.072f,.144f},1.62f);
 for(float x:{-2.145f,2.145f})b.cube(sign,{x,0,.06f},{.105f,8.811f,.315f},Metal);
 city.tower(a*tr({7,0,-6.37f})*ry(-18),8.463f,33,12,1,Glass,2);
 b.cube(a,{3.41f,18,-.59f},{1.86f,33.64f,9.171f},Plain,{.017f,.031f,.051f});
 }
 void scene(float f){
 front(tr({-2.57f,0,-43}));west(tr({-19.99f,0,-21.85f})*ry(13)*sc({.878f,.944f,.97f}));east(tr({25.99f,0,-23})*ry(-12)*sc({.911f,1.26f,.97f}));
 for(int k:{-1,1}){
 for(int j=0;j<8;j++){
 T a=tr({k*(23.12f+4.42f*j),0,-47-17.27f*j})*ry(-k*(51+2*j));
 city.tower(a,11,15+noise(127*j+13)*12,13,7+j,j%3?Concrete:Glass,2);
 if(j>0){city.board(a*rz(90),{8.59f,5.31f,6.86f},14.26f,1.57f,j*3+1);}
 if(j%2==0)city.board(a*rz(90),{6.13f,-3.24f,7.791f},8.12f,1.19f,3*j+k);}
 for(int j=0;j<5;j++){
 T a=tr({k*(32.31f+11.96f*j),0,-26-12.13f*j})*ry(-k*36);
 city.tower(a,13.3f,14+8.54f*noise(k*18+j),14.35f,j+3,Concrete,3);}
 }
 for(int i=0;i<8;i++)for(int side:{-1,1}){
 T a=tr({side*(36.5f+6.56f*i),0,-59.15f-i*11})*ry(-59.f*side);
 float h=11.3f+noise(i+53)*8.43f;
 city.tower(a,11,h,12,i+19,Concrete,1);
 city.board(a,{0,h-.66f,6.2f},6.65f,2.97f,i+33);
 city.board(a*rz(90),{7.94f,4.71f,6.53f},12.63f,.966f,i+17);
 prop.car(tr({side*(21.37f+4.58f*i),0,-31.04f-10.49f*i})*ry(side*58.f),i+11);
 prop.pole(tr({side*(24.63f+i*5.8f),0,-38.f-11.25f*i})*ry(20.f*side));}
 for(int side:{-1,1}){
 T mast=tr({7.68f*side+2.49f,0,9.75f})*ry(side>0?7.f:184.f);
 if(side<0)mast=tr({-15.92f,0,-5.91f})*ry(90);
 b.rod(mast,{0,0,0},{0,6.41f,0},.082f,Black);
 V a=Y*6.41f;
 for(int j=1;j<=9;j++){
 float u=1.57f*j/9;V p={cosf(u)-1,6.41f+1.24f*sinf(u),0};b.rod(mast,a,p,.062f,Black);a=p;}
 b.rod(mast,a,{-5.68f,7.65f,0},.052f,Black);
 b.cube(mast,{-5.06f,7.27f,-.064f},{1.797f,.599f,.187f},Black);
 for(int j=0;j<3;j++)b.cube(mast,{-5.63f+.566f*j,7.31f,.042f},{.507f,.107f,.215f},Metal);
 for(float x:{-2.63f,-1.92f}){
 b.cube(mast,{x,7.77f,0},{.467f,1.063f,.063f},Plain,{.791f,.733f,.64f});}
 b.cube(mast,{0,4.94f,0},{.329f,.837f,.387f},Black);}
 }
};
