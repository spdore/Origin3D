#pragma once
#include "geometry.h"
struct Lettering{
 Batch& b;
 // Each adjacent pair is a point on a ten-unit pen grid. A slash lifts the pen.
 static const char* glyph(char c){
 switch(c){
 case 'A':return "0902208089/0484";
 case 'B':return "09007081837404/7485887909";
 case 'C':return "801001081989"; 
 case 'D':return "09006082876909";
 case 'E':return "80100108091989/0484";
 case 'F':return "09011080/0474";
 case 'G':return "801001081979888444";
 case 'H':return "0009/8089/0484";
 case 'I':return "0009";
 case 'J':return "8087791908";
 case 'K':return "0009/800489";
 case 'L':return "00081989";
 case 'M':return "0900458089";
 case 'N':return "09008980";
 case 'O':return "107081887919080110";
 case 'P':return "09007081837404";
 case 'Q':return "107081887919080110/5689";
 case 'R':return "09007081837404/4489";
 case 'S':return "80100103147485887909";
 case 'T':return "0080/4049";
 case 'U':return "000819798880";
 case 'V':return "004980";
 case 'W':return "0009448980";
 case 'X':return "0089/8009";
 case 'Y':return "004580/4549";
 case 'Z':return "00800989";
 case '0':return "107081887919080110/0871";
 case '1':return "204049";
 case '2':return "007081837414050989";
 case '3':return "007081837414/7485887909";
 case '4':return "000584/6069";
 case '5':return "8000047485887909";
 case '6':return "80100108197988857404";
 case '7':return "0302208059";
 case '8':return "107081837414030110/1405081979888574";
 case '9':return "84140301107081887919";
 case '.':return "4849";
 case '-':return "1474";
 case '(':return "40030749";
 case ')':return "40838749";
 case '/':return "8009";
 default:return "";
 }}
 static float advance(char c){return c=='I'?3.12f:c==' '?6.33f:c=='.'?4.1f:10.6f;}
 void print(T t,const string&word,float width,float thickness=1.f,int material=Line,V color=white,float seed=0){
 float n=0;for(char c:word)n+=advance(c);
 float x=-.5f*(n-2.6f);
 t=t*scale(width/(n-2.6f));
 for(char c:word){
 const char* seq=glyph(c);V p{};bool down=false;
 while(*seq){
 if(*seq=='/'){seq++;down=false;continue;}
 float a=float(*seq++-'0'),y=float(*seq++-'0');
 V q={x+a,4.5f-y,0};
 if(down&&len(p-q)>.001f){
 T pen=axis(p,q);float l=len(p-q);
 b.cube(t*pen,{0,.5f*l,0},{thickness,l+.73f*thickness,.26f},material,color,seed);}
 down=true;p=q;
 }
 x+=advance(c);
 }}
 void title(float f,int id,Camera&cam,LightState&light){
 cam={{0,0,10},{0,0,0},2*atanf(.1f)/rad};light.card=id;
 if(id<4){
 float t=ramp(0,72,f-(id==1?1670:id==2?2210:3177));
 string text=id==1?"IN A TIME OF DESTRUCTION":id==2?"HE RETURNS":"THE ULTIMATE BATTLE BEGINS";
 float width=(id==1?2.33f:id==2?.91f:2.31f)*mix(.88f,1.18f,t);
 T skew{};skew.y.x=.096f;print(skew,text,width,1.196f);return;
 }
 light.fade=1;
 auto stroke=[&](T t,V p,V q,float width){
 T r=t*axis(p,q);float h=len(p-q);b.cube(r,{0,h*.5f,0},{width,h+.0014f,.008f},Line,white,1);};
 for(int k:{-1,1}){
 T t=tr({.282f*k,.086f,0});
 V a={-.098f,.024f,0};
 for(int i=1;i<=15;i++){
 float angle=(PI*.5f)*i/15;
 V c={-.098f+.096f*(1-cosf(angle)),.024f+.086f*sinf(angle),0};
 stroke(t,a,c,.034f);a=c;}
 stroke(t,{-.007f,.11f,0},{.115f,.11f,0},.034f);
 stroke(t,{.096f,.118f,0},{.012f,-.128f,0},.0361f);}
 print(tr({1.385f,-.883f,0}),"(C) TSUBURAYA PRODUCTIONS.",.572f,1.07f,Line,white,2);
 }
};
