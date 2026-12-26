#include "scene.h"
#include "format.h"
int main(int argc,char**argv)try{
 Scene s;ofstream csv("reports/skeleton.csv");
 csv<<"frame,side,arm_x,arm_y,arm_z,upper_x,upper_y,upper_z,curl,wx,wy,ex,ey,shoulder_x,shoulder_y,foot_x,foot_y,knee_x,knee_y,shin,forearm,hip_flex\n";
 int count=0;cout<<fixed<<setprecision(2);
 for(int f=0;f<F;f++){
 s.evaluate(float(f));auto&h=s.hero;
 if(!s.b.items[h.chest].size())continue;
 auto px=[&](V p){V v=s.cam.project(p);return V{v.x*960,v.y*540,v.z};};
 bool show=false;for(int i=1;i<argc;i++)if(f==atoi(argv[i]))show=true;
 for(int j=0;j<2;j++){
 V a=h.shoulder[j],w=h.wrists[j],e=h.elbows[j];
 V u=h.chestSpace.unrot(unit(e-a)),d=h.chestSpace.unrot(w-a);
 V A=px(a),W=px(w),E=px(e),S=px(h.soles[j]),K=px(h.knees[j]);
 auto hip=V{j?1.87f:-1.87f,-.22f,0};auto&o=s.b.items[h.legLive[j].shape].front();
 T root{o.x.a,o.y.a,o.z.a,o.o.a};
 float bend=acosf(clamp(dot(unit(e-a),unit(w-e)),-1.f,1.f))/rad;
 float flex=acosf(clamp(dot(unit(h.knees[j]-root(hip)),-h.chestSpace.y),-1.f,1.f))/rad;
 csv<<f<<","<<j<<","<<d.x<<","<<d.y<<","<<d.z<<","<<u.x<<","<<u.y<<","<<u.z<<","<<bend<<","<<W.x<<","<<W.y<<","<<E.x<<","<<E.y<<","<<A.x<<","<<A.y<<","<<S.x<<","<<S.y<<","<<K.x<<","<<K.y<<","<<len(h.soles[j]-h.knees[j])<<","<<len(w-e)<<","<<flex<<"\n";
 auto pos=[](V a){cout<<int(a.x)<<","<<int(a.y)<<"("<<int(a.z)<<") ";};
 if(show){
 cout<<f<<" "<<j<<" l "<<len(d)<<" delt "<<u.x<<","<<u.y<<","<<u.z<<" flexion "<<bend<<" S ";pos(A);cout<<" E ";pos(E);cout<<" W ";pos(W);cout<<" hip "<<flex<<" knee ";pos(K);cout<<"foot ";pos(S);cout<<endl;
 if(!j){
 for(int i=0;i<5;i++){auto&c=h.fingers[0][i];auto&b=h.handPose[0];cout<<i<<" ";pos(px(b(c.a)));pos(px(b(c.c)));pos(px(b(c.d)));pos(px(b(c.e)));}cout<<endl;}}
 count++;}}
 cout<<count<<endl;
}catch(const exception&e){cerr<<e.what();return 1;}
