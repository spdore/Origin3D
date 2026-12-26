#include "scene.h"
#include "format.h"
int main(int argc,char**argv)try{
 Scene s;ofstream csv("reports/wrist.csv");
 csv<<"frame,side,twist,flex,lower,elbowx,elbowy,wx,wy,sideU,sideV\n";
 for(int k=0;k<F;k++){
 s.evaluate(float(k));
 auto&h=s.hero;
 if(s.b.items[h.chest].empty())continue;
 for(int i=0;i<2;i++){
 auto&arm=h.armLive[i];
 auto&hand=h.handPose[i];
 V dir=unit(h.wrists[i]-h.elbows[i]);
 int at=arm.base+63*(arm.n+1);
 auto axis=[&](int id){return unit(h.chestSpace.rot(s.b.vertices[at+id].p-s.b.vertices[at+id-arm.n/2].p));};
 V right=axis(arm.n*3/4),front=axis(arm.n/2);
 V newY=unit(hand.y);
 V turn=cross(dir,newY);
 auto rot=[&](V x){return x+cross(turn,x)+cross(turn,cross(turn,x))/max(.0001f,1+dot(dir,newY));};
 V el=s.cam.project(h.elbows[i]),w=s.cam.project(h.wrists[i]);
 float angle=atan2f(dot(hand.z,rot(right)),dot(hand.z,rot(front)))/rad;
 float flex=acosf(clamp(dot(dir,newY),-1.f,1.f))/rad;
 csv<<k<<","<<i<<","<<angle<<","<<flex<<","<<dot(dir,unit(h.wrists[i]-h.shoulder[i]))<<","<<el.x<<","<<el.y<<","<<w.x<<","<<w.y<<","<<dot(dir,hand.x)<<","<<dot(dir,hand.z)<<"\n";
 for(int j=1;j<argc;j++)if(k==atoi(argv[j])&&i==0){
 cout<<k<<" tilt "<<flex<<" twist "<<angle<<" elbow "<<el.x*576<<","<<el.y*324<<" wrist "<<w.x*576<<","<<w.y*324<<endl;
 auto print=[](V p){cout<<fixed<<setprecision(2)<<" ("<<p.x<<","<<p.y<<","<<p.z<<")";};
 for(auto a:h.fingers[i]){print(a.a);print(a.c);print(a.d);print(a.e);cout<<endl;}}}}
}catch(const exception&e){cerr<<e.what();return 1;}
