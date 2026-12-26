#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <thread>
#include "observe.h"
#include "optical.h"
using namespace optical;
int main(int argc,char**argv)try{
 string tag=argc>1?argv[1]:"eyes-render";
 Scene s;Renderer g(2560,1440,s.b,2048);
 ComPtr<IDXGIDevice> scheduler;if(SUCCEEDED(g.d.As(&scheduler)))scheduler->SetGPUThreadPriority(-4);
 gauge::Observer dev(g);
 ifstream raw("work/source.yuv",ios::binary);
 ofstream csv("reports/"+tag+".csv");vector<U>pixels;
 vector<Byte>ref(Raw),rendered(Raw);
 csv<<"frame,eye,cx,cy,major,minor,angle,rx,ry,rl,rw,theta,dx,dy,angle_error,dist,error_mask\n";
 double n=0,e=0,l=0,m=0,t=0,mae=0,miss=0;
 raw.seekg(I(2114)*Raw);
 for(int f=2114;f<2210;f++){
 if(!raw.read((char*)ref.data(),Raw))throw runtime_error("source");
 dev.develop(s,f,pixels);
 for(int j=0;j<176;j++)for(int i=0;i<W;i++){
 auto p=pixels[j*W+i];rendered[j*W+i]=p&255;int k=N+j/2*W+(i&~1);rendered[k]=(p>>8)&255;rendered[k+1]=(p>>16)&255;}
 auto&o=s.b.items[s.hero.helmet.skin].at(0);
 Pair a{f,T{o.x.a,o.y.a,o.z.a,o.o.a},View(s.cam)},b=a;
 collect(a,ref.data());collect(b,rendered.data());
 V pivot=s.cam.project(s.hero.skullPoint);
 int amount=0,sum=0;
 for(int y=max(0,int(pivot.y*H)-80);y<min(176,int(pivot.y*H)+82);y++)
 for(int x=max(0,int(pivot.x*W)-85);x<min(W,int(pivot.x*W)+85);x++){
 sum+=abs(int(ref[y*W+x])-int(rendered[y*W+x]));amount++;}
 for(int k=0;k<2;k++){
 auto&u=a.eye[k],&v=b.eye[k];if(!u.area)continue;if(!v.area){miss++;continue;}
 V d=u.c-v.c;
 double dist=len(d),da=diff(u.angle,v.angle);
 n++;e+=dist*dist;t+=da*da;l+=abs(u.major-v.major);m+=abs(u.minor-v.minor);mae+=double(sum)/max(1,amount);
 csv<<f<<","<<k<<","<<u.c.x<<","<<u.c.y<<","<<u.major<<","<<u.minor<<","<<u.angle<<","<<v.c.x<<","<<v.c.y<<","<<v.major<<","<<v.minor<<","<<v.angle<<","<<d.x<<","<<d.y<<","<<da<<","<<dist<<","<<double(sum)/max(1,amount)<<"\n";}
 }
 if(!csv||!n)return 1;
 cout<<n<<" matched, "<<miss<<" missing. Centroid RMS "<<sqrt(e/n)<<" px, orientation RMS "<<sqrt(t/n)<<" deg, radii MAE "<<l/n<<", "<<m/n<<" px, crop MAE "<<mae/n<<endl;
}catch(const exception&e){cerr<<e.what();return 1;}
