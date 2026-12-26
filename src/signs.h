#pragma once
#include "lettering.h"
// All lettering is generated on the CPU. Each row is a local-space storefront stencil.
vector<unsigned char> makeSigns(){
 const char* words[]={"H.I.S","ENERGY","TOKYO","UC","109","SHIBUYA","COFFEE","VISION",
 "TOHO","STATION","NEWS","THEATER","QFRONT","IN","CALORIE","TSUTAYA",
 "STAGE","METRO","HOTEL","JAPAN","24H","SKY","CENTER","HACHIKO",
 "CITY","CINEMA","PARK","F4","B1","JR","MUSIC","LIVE"};
 constexpr int w=512,h=128*64;
 vector<unsigned char> image(w*h,0);
 auto line=[&](float x,float y,float x1,float y1,float r){
 float a=x1-x,c=y1-y,n=1/max(a*a+c*c,.00001f);
 for(int j=max(0,int(min(y,y1)-r-1));j<min(h,int(max(y,y1)+r+2));j++)
 for(int i=max(0,int(min(x,x1)-r-1));i<min(w,int(max(x,x1)+r+2));i++){
 float t=sat(((i-x)*a+(j-y)*c)*n),u=i-x-t*a,v=j-y-t*c;
 unsigned char value=static_cast<unsigned char>(sat(r+.5f-sqrtf(u*u+v*v))*255);
 image[j*w+i]=max(image[j*w+i],value);
 }};
 for(int k=0;k<32;k++){
 string name=words[k];float total=-2.6f;
 for(char c:name)total+=Lettering::advance(c);
 float sx=min(19.f,421.f/total),sy=min(8.36f,sx*1.48f),x=.5f*(w-total*sx);
 float r=min(sx,sy)*(.64f+(k%3)*.087f);
 for(char c:name){
 auto g=Lettering::glyph(c);float px=0,py=0;bool active=false;
 while(*g){
 if(*g=='/'){g++;active=false;continue;}
 float a=x+(*g++-'0')*sx,by=k*128+64+(*g++-'0'-4.5f)*sy;
 if(active)line(px,py,a,by,r);
 px=a;py=by;active=true;}
 x+=sx*Lettering::advance(c);}
 if(k%4==0){line(20,k*128+10,491,k*128+10,2);line(20,k*128+118,491,k*128+118,2);}
 }

 // Architectural lettering on an unrolled storefront stencil, independent
 // of the orbit camera. Imperial blue-black ink on cream and a burgundy
 // vertical enamel sign. The lower mark is also used by the station hotel.
 auto path2=[&](const char*s,float x,float y,float w,float h,float r){
 bool prior=false;float a=0,b=0;
 while(*s){
 if(*s=='/'){prior=false;s++;continue;}
 float u=x+(*s++-'0')*w/9.0f,v=y+(*s++-'0')*h/9.0f;
 if(prior)line(a,b,u,v,r);
 a=u;b=v;prior=true;}};
 const char* rent[]={
 "5051/92121609/5348/2978/6689",
 "313203/1282/5054/0494/1619898616",
 "0191/3032/6062/1224948112/1363/0595/4455/3607/667798/1727676849/3759",
 "3004/2204/1282/0217/5041/1383/1484/151585/4846/0797/4709/5799",
 "1217878212/4049"};
 for(int j=0;j<5;j++)path2(rent[j],62+68.f*j,4123,46,60,3.7f);
 int offset=0;
 for(char c:string("03-2543-7771")){
 path2(Lettering::glyph(c),46.f+(offset++)*30,4208,25,46,2.72f);}
 const char* vertical[]={"1115/61654729","325818/513683/7499","4042/131383857749","12824519/5689"};
 for(int j=0;j<4;j++)path2(vertical[j],138,4695.f+215*j,159,176,21.f);
 const char* side[]={"1171/1474/0989","20362719/6069/0282/0696","5241321406264632857969"};
 for(int j=0;j<3;j++)path2(side[j],332,4679.f+124*j,87,96,8.13f);
 for(int i=0;i<7;i++){
 float t=.225f+i*.186f;
 float x=463-302*cosf(t),y=4679-192*sinf(t);
 line(x,y,x+1,y+1,13.f+i*1.5f);}

 return image;
}
