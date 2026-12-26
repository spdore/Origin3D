#pragma once
#include "geometry.h"
#include "lift.h"
#include "block_keys.h"
namespace Atrium {
inline T center(){return tr(pivot)*ry(yaw);}
inline V glint(){return center()({-wingWidth,wingHeight,-wingInset});}
struct Street{
 Batch &b;
 void high(){
 T t=center();
 // Independent setbacks and mullion grids for the four glazed volumes.
 auto wing=[&](float a,float e,float z,float rear,float top,int family,float floor){
 float span=e-a,depth=z-rear,rise=top-floor;
 b.cube(t,{(a+e)*.5f,floor+rise*.5f,(z+rear)*.5f},{span,rise,depth},AtriumGlass,{.134f,.181f,.231f},float(family));
 for(int j=0;j<2;j++){
 auto p=t*tr({a,0,z})*ry(-90.f*j);
 float wide=j?depth:span;
 // Under a -90 degree rotation local -X runs toward the back.
 float beginX=j?-wide:0;
 auto panel=[&](float x,float y,float z,V size,V c){b.cube(p,{beginX+x,y,z},size,Plain,c);};
 V c=j?V{.19f,.211f,.246f}:V{.39f,.415f,.451f};
 V rail=j?V{.079f,.099f,.143f}:V{.33f,.351f,.4f};
 if(family==3)c=c*.62f;
 float cap=family==1?1.26f:family==3?.45f:.34f;
 panel(.5f*wide,top-.5f*cap,.023f,{wide+.04f,cap,.086f},c);
 panel(.5f*wide,top-.029f,.088f,{wide+.075f,.063f,.111f},c*1.2f);
 float grid=family==1?.65f:family==3?1.09f:1.5f;
 int count=max(2,int(roundf(wide/grid)));
 bool dark=j&&family!=3;
 for(int k=0;k<=count;k++){
 bool edge=k==0||k==count;
 float width=edge?.099f:.026f;
 panel(wide*k/count,top-.5f*rise,.058f,{width,rise,.064f},edge?c:rail*(dark?.41f:.711f));}
 int stories=max(4,int(roundf((rise-cap)/(family==1?1.15f:2.04f))));
 for(int k=1;k<=stories;k++){
 float y=top-cap-k*(rise-cap)/stories;
 panel(wide*.5f,y,.053f,{wide,.043f,.08f},rail*.51f);
 if(family==3&&k%3==0)panel(wide*.5f,y-.063f,.062f,{wide,.095f,.107f},rail*.76f);}
 }}
 ;
 wing(0,w,0,-d,h,1,base);
 wing(-wingWidth,-.015f,-wingInset,-d,wingHeight,2,base);
 wing(-wingWidth-coreWidth,-wingWidth-.014f,-wingInset-coreSide,-d-roof,coreH,4,base);
 // Side service cap and thin maintenance rail.
 wing(-left,right-left,fwd,-d-roof-1.025f,base,3,0);
 V silver={.35f,.394f,.43f};
 for(float a:{-.06f,-wingWidth-.06f}){
 float z=a<-.15f?-wingInset-coreSide:-wingInset;
 b.cube(t,{a,(wingHeight+base)/2,z},{.164f,wingHeight-base,.268f},Metal,silver);
 b.cube(t,{a,(wingHeight+base)/2,z+.15f},{.232f,wingHeight-base,.098f},Plain,silver*1.41f);}
 b.cube(t,{-wingWidth+.016f,.5f*(wingHeight+base),-wingInset-.311f},{.344f,wingHeight-base,.62f},Plain,{.52f,.554f,.615f});
 for(int i=0;i<15;i++)b.cube(t,{-wingWidth-.176f,.86f+(i+.5f)*(coreH-1)/15,-d-.42f},{.055f,.426f,.181f},Black);
 for(int i=0;i<2;i++){
 T p=t*tr({-left,base,fwd})*ry(-90*i);
 float length=i?d+roof+1.025f+fwd:right;
 float sign=i?-1.f:1.f;
 for(float y:{-.21f,-.8f}){
 b.cube(p,{sign*length*.5f,y,.087f},{length+.19f,.21f,.226f},Plain,silver*.813f);
 b.cube(p,{sign*length*.5f,y+.128f,.211f},{length+.119f,.059f,.091f},Metal,silver*1.516f);}
 b.cube(p,{sign*length*.5f,.136f,-.03f},{length,.33f,.128f},Plain,silver*.58f);
 b.cube(p,{sign*length*.5f,.33f,.008f},{length,.071f,.201f},Plain,silver*1.61f);}
 for(int i=0;i<3;i++)b.cube(t,{.12f+i*2.2f,base+.32f,.89f},{1.91f,.64f,1.04f},Plain,silver*.7f);
 }
 void post(T p,V target,float height){
 b.rod(p,target,target+Y*height,.041f,Metal);
 for(int i=0;i<4;i++){
 T f=p*tr(target)*ry(i*90.f+17);
 b.cube(f,{.32f,height*.60f,0},{.012f,.028f,.68f},Metal);
 b.cube(f,{.31f,height*.661f,0},{.064f,height*.461f,.109f},Plain,{.22f,.206f,.189f});
 b.rod(f,{0,.25f*height,0},{.323f,.48f*height,0},.027f,Metal);}}
 void mid(){
 T t=tr(officeCorner)*ry(plan);
 // Recessed office tiers. Warm granite spandrels alternate with continuous
 // bands of bronze-tinted glass. Near and oblique walls have the same pitch.
 float w=15.942f,d=13.21f,h=alt,unit=h/12;
 b.cube(t,{-w*.5f,h*.5f,-d*.5f},{w-.21f,h-.14f,d-.28f},AtriumGlass,{.038f,.052f,.067f},5);
 for(int j=0;j<4;j++){
 T q=t*ry(j*90);
 float span=j%2?d:w;
 if(j==2)q=t*tr({-w,0,-d})*ry(180);
 if(j==3)q=t*tr({-w,0,-d})*ry(-90);
 float side=(j%2?1.f:-1.f);
 V c=j%2?V{.44f,.22f,.124f}:V{.251f,.135f,.096f};
 for(int k=0;k<=12;k++){
 float y=h-unit*k;
 b.cube(q,{span*.5f*side,y-unit*.174f,-.056f},{span+.041f,.35f*unit,.143f},Plain,c);
 b.cube(q,{span*.5f*side,y-.351f*unit,-.031f},{span+.06f,.059f,.17f},Plain,c*.37f);
 for(float part:{.07f,.28f})b.cube(q,{span*.5f*side,y-unit*part,.016f},{span,.014f,.004f},Plain,c*.621f);}
 for(int u=0;u<=14;u++)b.cube(q,{side*u*span/14,.5f*h,-.101f},{.047f,h,.067f},Plain,{.038f,.049f,.056f});
 b.cube(q,{0,h*.5f,-.078f},{.068f,h,.146f},Metal,{.123f,.113f,.096f});}
 T board=t*tr({-.5f*5.27f,alt+depth*.5f+.133f,-.326f})*ry(16);
 b.cube(board,{0,0,-.092f},{10.31f,depth+.433f,.17f},Plain,{.462f,.405f,.334f});
 b.cube(board,{0,0,.014f},{10.23f,depth+.351f,.05f},Enamel,{.869f,.83f,.772f},0);
 b.cube(board,{5.111f,0,-.476f},{.051f,depth+.391f,.968f},Light,{.44f,.398f,.371f});
 for(int k=0;k<14;k++){
 b.cube(board,{k*.761f-4.93f,.183f,-.203f},{.059f,depth+.221f,.05f},Metal);
 b.rod(board,{k*.761f-4.93f,-1.332f,-1.041f},{k*.761f-4.93f,.852f,-.202f},.037f,Metal);}
 post(t,{0,alt,-.034f},1.66f);
 }
 void perimeter(){
 T host=tr(Lift::hotel)*ry(33.52f);
 float h=Lift::hotel.y;
 b.cube(host,{-8.81f,-h*.5f,-5.7f},{17.4f,h,11.13f},AtriumGlass,{.035f,.069f,.083f},6);
 for(int k=0;k<=8;k++){
 float a=-k*h/8;
 float q=k<5?.546f:1.24f;
 V trim=k<5?V{.74f,.693f,.672f}:V{.493f,.315f,.207f};
 b.cube(host,{-8.8f,a-q*.5f,-.28f},{17.6f,q,.55f},Plain,trim);
 b.cube(host,{-8.8f,a-.015f,.047f},{17.61f,.081f,.123f},Metal,trim);
 if(k<5)for(int j=0;j<16;j++){
 float x=-.66f-j*1.076f;
 b.cube(host,{x,a-1.234f,-.034f},{.083f,2.38f,.143f},Plain,trim*.781f);
 b.cube(host,{x-.498f,a-2.41f,.067f},{.948f,.258f,.277f},Metal,trim*.483f);
 if(j%4==0)b.cube(host,{x-.488f,a-2.13f,.023f},{.773f,.269f,.32f},Plain,trim*.763f);}}
 b.cube(host,{-8.8f,.426f,-.26f},{17.61f,.86f,.47f},Plain,{.813f,.778f,.654f});
 for(int i=0;i<=4;i++)b.cube(host,{-i*4.31f,-.791f*h,-.213f},{.824f,.351f*h,.617f},Plain,{.488f,.361f,.287f});
 b.cube(host,{-5.35f,-4.921f,.203f},{7.72f,2.051f,.24f},Sign,{.787f,.508f,.08f},6.78f);
 b.cube(host,{-5.35f,-6.228f,.186f},{7.71f,.581f,.311f},Sign,{.181f,.021f,.047f},4.01f);
 b.cube(host,{-9.85f,-14.372f,.083f},{17.96f,.693f,.271f},Sign,{.46f,.182f,.103f},.12f);
 b.cube(host,{-16.7f,2.68f,-2.11f},{5.6f,5.5f,4.01f},Plain,{.427f,.379f,.303f});
 b.cube(host,{-13.f,2.48f,-.09f},{10.78f,3.75f,.237f},Sign,{.008f,.136f,.053f},4.13f);
 V a=Lift::sign;
 T s=tr(a)*ry(24.7f);float width=2.64f,height=7.1f;
 b.cube(s,{0,-height*.5f,-.278f},{width+.31f,height+.19f,.558f},Plain,{.43f,.437f,.448f});
 b.cube(s,{0,-height*.5f,.044f},{width,height,.121f},Enamel,{.447f,.018f,.045f},1);
 b.cube(s,{width*.5f,-height*.5f,.043f},{.07f,height,.211f},Plain,{.055f,.037f,.038f});
 for(float j:{-.99f,1.f})b.cube(s,{j,-height*.861f,-.271f},{.09f,height,.09f},Metal);
 T mid=tr(Lift::mast)*ry(-35);
 float height2=Lift::mast.y;
 b.cube(mid,{-6.49f,-.509f*height2,-5.22f},{12.12f,height2,9.94f},AtriumGlass,{.052f,.093f,.125f},6);
 for(int j=0;j<=3;j++)b.cube(mid,{-j*4.f,-height2*.5f,-.238f},{1.24f,height2,.566f},Plain,{.46f,.43f,.372f});
 for(float v=-1.f;v>-height2;v-=2.71f)b.cube(mid,{-6.1f,v,-.171f},{12.6f,.743f,.294f},Plain,{.357f,.35f,.313f});
 post(mid,{-4,0,-.35f},4.3f);
 b.cube(mid,{-5,1,-2},{2,2.11f,3.55f},Metal);
 b.cube(mid,{-11,.78f,-1.29f},{.6f,2.41f,1.6f},Plain,{.665f,.604f,.481f});
 // Pedestrian-level architecture beyond the beginX hero's foot.
 T van=tr({-15.5f,0,-3.8f})*ry(-65);
 b.cube(van,{0,1.68f,0},{2.38f,3.041f,6.46f},Plain,{.113f,.095f,.116f});
 b.cube(van,{-1.21f,1.68f,.01f},{.061f,2.42f,6.28f},Sign,{.591f,.079f,.045f},.918f);
 b.cube(van,{0,.7f,3.25f},{2.32f,.124f,.09f},Metal);
 for(float k:{-1.f,1.f})for(float z:{-2.16f,2.16f})b.rod(van,{.87f*k,.521f,z},{1.12f*k,.521f,z},.516f,Black);
 b.cube(tr({-9.4f,-.027f,14.05f})*ry(-6),{},{11.04f,.128f,2.26f},Rock,{.139f,.145f,.151f});
 }
 void build(){high();mid();perimeter();}
};
}
