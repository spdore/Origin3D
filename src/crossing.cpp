#include "scene.h"
#include "intersect.h"
#include <chrono>
using namespace meshQA;
struct Span{int n=0;V begin{1,1,0},end{};V radial{};V sum{},lo{1e5f,1e5f,1e5f},hi{-1e5f,-1e5f,-1e5f};};
int main(int argc,char**argv)try{
 if(argc<4){cerr<<"crossing [part:0 hand,1 body] [csv] frame ... or range first end step\n";return 1;}
 int mode=atoi(argv[1]);ofstream csv(argv[2]);if(!csv)throw runtime_error("output");
 csv<<"frame,side,partA,partB,pairs,a_min,b_min,a_max,b_max,uvspan,diameter,screen_x,screen_y,depth,aroundA,aroundB\n";
 vector<int> frames;
 if(string(argv[3])=="range"&&argc>6){for(int f=atoi(argv[4]);f<atoi(argv[5]);f+=max(1,atoi(argv[6])))frames.push_back(f);}
 else for(int k=3;k<argc;k++)frames.push_back(atoi(argv[k]));
 Scene s;int grand=0,n=0;
 auto start=chrono::steady_clock::now();
 for(int k:frames){
 s.evaluate(float(k));auto&h=s.hero;auto&b=s.b;
 if(b.items[h.chest].empty())continue;
 for(int i=0;i<(mode==0?2:1);i++){
 Tree t;
 auto hand=[&](int i,int base){
 auto&g=h.glove[i];t.add(b,g.palm.shape,base);
 for(int j=0;j<5;j++)t.add(b,g.tube[j].shape,base+j+1);
 t.add(b,h.armLive[i].shape,base+6,mode==0?96*6*55:0);};
 if(mode==0)hand(i,0);
 if(mode==1||mode==2){hand(0,0);hand(1,10);t.add(b,h.chest,20);t.add(b,h.pelvis.belt.shape,21);
 for(int j=0;j<2;j++)t.add(b,h.legLive[j].shape,22+j);}
 if(mode==2){
 for(int j=0;j<2;j++)t.add(b,h.footwear.shape[j],24+j);
 t.add(b,h.neck.mesh.shape,26);}
 map<pair<int,int>,Span> groups;
 int total=0;
 t.collide([&](auto&a,auto&b,V w){
 auto&r=groups[{a.part,b.part}];V uv={a.v,b.v};
 r.radial=r.radial+V{a.u,b.u};r.n++;r.begin=lower(r.begin,uv);r.end=upper(r.end,uv);
 r.sum=r.sum+w;r.lo=lower(r.lo,w);r.hi=upper(r.hi,w);total++;});
 if(frames.size()<=18)cout<<k<<" "<<i<<" ["<<total<<"]"<<fixed<<setprecision(2);
 if(total==0)csv<<k<<","<<i<<",-1,-1,0,0,0,0,0,0,0,0,0,0,0,0\n";
 for(auto&item:groups){
 auto&r=item.second;auto [a,bpart]=item.first;V center=s.cam.project(r.sum/r.n);
 float extent=len(r.hi-r.lo);
 if(frames.size()<=18)cout<<" "<<a<<"x"<<bpart<<" "<<r.n<<" @"<<r.begin.x<<","<<r.begin.y<<" d"<<extent;
 csv<<k<<","<<i<<","<<a<<","<<bpart<<","<<r.n<<","<<r.begin.x<<","<<r.begin.y<<","<<r.end.x<<","<<r.end.y<<","<<len(r.end-r.begin)<<","<<extent<<","<<center.x<<","<<center.y<<","<<center.z<<","<<r.radial.x/r.n<<","<<r.radial.y/r.n<<"\n";}
 if(frames.size()<=18)cout<<endl;
 grand+=total;n++;}
 }
 cout<<n<<" passes, "<<grand<<" intersecting pairs in "<<chrono::duration<double>(chrono::steady_clock::now()-start).count()<<"s\n";
}catch(const exception&e){cerr<<e.what();return 1;}
