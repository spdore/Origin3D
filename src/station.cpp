#include "scene.h"
int main(int argc,char**argv){
 Scene s;
 cout<<fixed<<setprecision(2);
 for(int i=1;i<argc;i++){
 float f=stof(argv[i]);
 s.evaluate(f);
 auto &c=s.cam;auto &h=s.hero;
 auto w=[](V p){cout<<"("<<p.x<<","<<p.y<<","<<p.z<<")";};
 cout<<f<<" camera ";w(c.eye);w(c.target);cout<<" fov="<<c.fov<<" roll="<<c.roll<<" shift="<<c.shiftX<<","<<c.shiftY<<" d=";w(c.forward());cout<<endl;
 auto u=[&](const char*name,V p){
 V q=c.project(p);
 cout<<name<<lround(q.x*576)<<","<<lround(q.y*324)<<" ";};
 T brick=Survey::brick.world(),office=Survey::office.world();
 for(int j=0;j<2;j++){
 u(j?"R":"L",h.soles[j]);u("toe",(tr(h.soles[j])*ry(j?22.f:-20.f))({0,0,4.83f}));
 u("k",h.knees[j]);u("hip",h.chestSpace.o+V{j?2.f:-2.f,0,0});u("s",h.shoulder[j]);u("e",h.elbows[j]);u("p",h.wrists[j]);}
 u("n",h.chestSpace({0,3,2.34f}));u("g",h.gemPoint);u("chin",h.skullPoint);cout<<endl;
 u("brickL",brick({-9,32.7f,8.9f}));u("brickR",brick({9,32.7f,8.9f}));u("base",brick({9,0,8.9f}));u("end",brick({9,32.7f,-8.5f}));
 u("peak",office({-4,89,6}));u("upper",office({14,89,6}));u("min",office({-12,85,-11.5}));u("glint",office({-11.42f,85.2f,3.71f}));
 u("pod",office({-17,50.2f,15.5f}));u("tip",office({17,50.2f,15.5f}));
 cout<<endl;
 }
}
