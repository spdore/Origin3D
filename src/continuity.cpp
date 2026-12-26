#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include "scene.h"
#include "gpu.h"
#include <sstream>
#include <thread>

struct Delta{
 int medium=0,large=0,peak=0;
 double mean=0;
 int minx=100000,miny=100000,maxx=0,maxy=0;
 void add(int d,int x,int y){
 if(d>=20)medium++;
 if(d>=52){
 large++;minx=min(minx,x);miny=min(miny,y);
 maxx=max(maxx,x);maxy=max(maxy,y);}
 peak=max(peak,d);mean+=d;}
};
Delta difference(const vector<U>&a,const vector<U>&b,int w){
 Delta d;
 for(size_t i=0;i<a.size();i++){
 U x=a[i],y=b[i];
 auto cd=[&](int s){return abs(int(x>>s&255)-int(y>>s&255));};
 int n=(cd(0)*77+cd(8)*150+cd(16)*29)>>8;
 d.add(n,int(i%w),int(i/w));}
 d.mean/=a.size();
 return d;
}
int main(int argc,char**argv)try{
 if(argc<2)throw runtime_error("continuity.exe report.csv [width] [rate 0=integer junctions] [first] [end]");
 auto arg=[&](int j,int d){return argc>j?atoi(argv[j]):d;};
 const int w=arg(2,320),h=w*9/16,hz=arg(3,0),first=arg(4,0),last=arg(5,F);
 if(w<64||w>3840||first<0||last>F||hz<0||hz>480)return 1;
 Scene sc;Renderer g(w,h,sc.b,1024);
 ComPtr<IDXGIDevice> dg;if(SUCCEEDED(g.d.As(&dg)))dg->SetGPUThreadPriority(-4);
 ofstream log(argv[1]);if(!log)throw runtime_error("report");
 log<<"frame,step,shot,delta_mean,delta20,delta52,max,x0,y0,x1,y1,eye_delta,turn,instances_before,instances_after,triangles_before,triangles_after,object_changes,near,hand_clearance_error,seam_error\n";
 vector<U> before,after;
 auto pose=[&](float f,vector<U>&p){
 sc.evaluate(f);g.render(sc.b,sc.cam,sc.light,f);g.pixels(p);};
 int visited=0,large=0;double worst=0;float when=0;
 auto objects=[&](){int n=0;for(auto&v:sc.b.items)n+=int(v.size());return n;};
 auto seam=[&](){
 float err=0;auto&h=sc.hero;auto&b=sc.b;
 if(b.items[h.chest].empty())return 0.f;
 auto world=[&](int shape,V p){
 auto&o=b.items[shape].front();return o.o.a+o.x.a*p.x+o.y.a*p.y+o.z.a*p.z;};
 for(int k=0;k<2;k++){
 auto&arm=h.armLive[k];
 for(int i=0;i<=arm.n;i++){
 V a=b.vertices[arm.base+i].p,c=b.vertices[h.neck.baseVertex[k][i]].p;
 err=max(err,len(world(arm.shape,a)-world(h.chest,c)));}
 auto&glove=h.glove[k];
 int flip=k?-1:1;
 for(int j=0;j<=arm.n;j++){
 int v=(arm.n*2+arm.n/2+flip*(j-arm.n/2-glove.shift))%arm.n;
 V a=b.vertices[arm.base+arm.m*(arm.n+1)+j].p,c=b.vertices[glove.palm.base+v].p;
 err=max(err,len(world(arm.shape,a)-world(glove.palm.shape,c)));}
 for(int m=0;m<5;m++){
 auto digit=glove.tube[m];
 for(int j=0;j<=digit.n;j++){
 V a=b.vertices[digit.base+j].p,c=b.vertices[glove.join(m,j)].p;
 err=max(err,len(world(digit.shape,a)-world(glove.palm.shape,c)));}}
 auto&leg=h.legLive[k];auto&belt=h.pelvis.belt;
 for(int i=0;i<=leg.n;i++){
 V a=b.vertices[leg.base+leg.m*(leg.n+1)+i].p,q=b.vertices[h.footwear.base[k]+i].p;
 err=max(err,len(world(leg.shape,a)-world(h.footwear.shape[k],q)));}
 for(int i=0;i<=leg.n;i++){
 int side=k?1:-1;
 int a=(side*(i-(k?24:72))+leg.n+48)%leg.n-48;
 if(abs(a)>32)continue;
 V p=b.vertices[leg.base+i].p,q=b.vertices[belt.base+64+side*(32-a)].p;
 err=max(err,len(world(leg.shape,p)-world(belt.shape,q)));}
 }
 auto&neck=h.neck.mesh;auto&belt=h.pelvis.belt;
 for(int j=0;j<=neck.n;j++){
 V p=b.vertices[neck.base+j].p;V q=h.neck.bind[j].p;
 err=max(err,len(world(neck.shape,p)-world(h.chest,q)));
 V u=b.vertices[belt.base+belt.m*(belt.n+1)+j].p;
 V v=h.neck.waist[j].p;
 err=max(err,len(world(belt.shape,u)-world(h.chest,v)));}
 return err;};
 float prior=-1;
 const int count=hz?int(ceil((last-first)*hz/24.)):last-first;
 if(hz){prior=float(first);pose(prior,before);}
 for(int id=hz?1:0;id<count;id++){
 float f=float(first+(hz?id*24./hz:id));
 for(int side=0;side<(hz?1:2);side++){
 float a=hz?prior:f-(side?0.f:.00048828125f),b=hz?f:f+(side?.00048828125f:0.f);
 if(!hz&&(f<=0||binary_search(begin(edits),end(edits),int(f))))continue;
 if(!hz&&side==0)pose(a,before);
 int n=objects(),i0=g.instances,t=g.triangles;
 Camera c=sc.cam;
 pose(b,after);
 if(shotNumber(a)==shotNumber(b)){
 auto d=difference(before,after,w);int k=shotNumber(a);
 int residual=0;
 if(!sc.b.items[sc.hero.chest].empty())residual=int(100000*max(sc.hero.residual[0],sc.hero.residual[1]));
 float z=0;
 for(auto&group:sc.b.items)for(auto&o:group){float dep=dot(o.o.a-sc.cam.eye,sc.cam.forward());if(dep>.01f&&dep<.41f)z++;}
 log<<fixed<<setprecision(6)<<a<<","<<b-a<<","<<k<<","<<d.mean<<","<<d.medium<<","<<d.large<<","<<d.peak<<","<<(d.large?d.minx:-1)<<","<<(d.large?d.miny:-1)<<","<<d.maxx<<","<<d.maxy<<","<<len(sc.cam.eye-c.eye)<<","<<len(sc.cam.forward()-c.forward())<<","<<i0<<","<<g.instances<<","<<t<<","<<g.triangles<<","<<objects()-n<<","<<int(z)<<","<<residual*.00001f<<","<<seam()<<"\n";
 if(d.mean>worst){worst=d.mean;when=a;}
 if(d.large>int(w*h*.005))large++;visited++;}
 before.swap(after);prior=b;}
 if(id%1200==0){cout<<id<<" / "<<count<<endl;log.flush();}}
 cout<<"same-shot pairs "<<visited<<" large transitions "<<large<<" worst mean "<<worst<<" at "<<when<<endl;
 return 0;
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
