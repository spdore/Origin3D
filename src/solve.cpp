#include "format.h"
#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <fstream>
#include <iostream>
using namespace std;
constexpr int w=276,h=155;
struct Mark{
 double x=0,y=0,r=0,g=0,b=0,n=0;
 void push(double X,double Y,int R,int G,int B){x+=X;y+=Y;r+=R;g+=G;b+=B;n++;}
 float u()const{return n>6?float(x/n/W):-1;}
 float v()const{return n>6?float(y/n/H):-1;}
};
struct Frame{float dx=0,dy=0,energy=0;Mark eye,gem,red,glow;};
int main(){
 ifstream f("work/source.yuv",ios::binary);vector<Byte>raw(Raw);vector<float>a(w*h),b(w*h);
 ofstream csv("reports/tracking.csv");csv<<"frame,dx,dy,mean,eyeU,eyeV,eyeCount,gemU,gemV,gemCount,redU,redV,redCount,glowU,glowV,glowCount\n";
 vector<Frame> frames(F);
 for(int i=0;i<F;i++){
 if(!f.read((char*)raw.data(),Raw))return 1;
 auto&t=frames[i];
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
 int u=4*x,v=4*y,k=v*W+u;
 b[y*w+x]=.25f*(raw[k]+raw[k+2]+raw[k+2*W]+raw[k+2*W+2]);t.energy+=b[y*w+x]/(w*h);
 }
 if(i){
 // Approximate dominant screen translation from a robust consensus of 12x12 block correspondences.
 int bins[17][17]={};
 for(int y=15;y<h-14;y+=13)for(int x=14;x<w-14;x+=15){
 float best=1e9f,var=0;int u=0,v=0;
 for(int r=-5;r<6;r+=2)for(int c=-5;c<6;c+=2){int k=(y+r)*w+x+c;var+=abs(a[k]-a[k+1])+abs(a[k]-a[k+w]);}
 if(var<150)continue;
 for(int step:{4,2,1}){int p=u,q=v;
 for(int j=-step;j<=step;j+=step)for(int l=-step;l<=step;l+=step){
 int X=p+l,Y=q+j;float error=(abs(X)+abs(Y))*.65f;
 for(int r=-5;r<6;r+=2)for(int c=-5;c<6;c+=2){int k=(y+r)*w+x+c;error+=abs(a[k]-b[k+Y*w+X]);}
 if(error<best){best=error;u=X;v=Y;}}}
 if(best<560)bins[8+u][8+v]++;
 }
 int high=0;for(int y=1;y<16;y++)for(int x=1;x<16;x++)if(bins[x][y]>high){high=bins[x][y];t.dx=(x-8)*4;t.dy=(y-8)*4;}
 if(high<6)t.dx=t.dy=0;
 }
 if(i>=1800&&i<3500){
 for(int y=0;y<H;y+=2)for(int x=0;x<W;x+=2){
 if(y<90&&(x>950||x<176))continue;
 int k=N+(y/2)*W+x;float Y=1.164f*(raw[y*W+x]-16),u=raw[k]-128,v=raw[k+1]-128;
 int r=int(Y+1.597*v),g=int(Y-.392*u-.813*v),b=int(Y+2.016*u);
 if(r>182&&g>146&&g-b>31&&r-g>4&&r-g<65)t.eye.push(x,y,r,g,b);
 if(r<108&&g>135&&b>116&&g-r>73&&abs(g-b)<47)t.gem.push(x,y,r,g,b);
 if(r>130&&r-g>70&&r-b>48)t.red.push(x,y,r,g,b);
 if(g>120&&g-r>33&&g-b>4)t.glow.push(x,y,r,g,b);
 }}
 csv<<i<<","<<t.dx<<","<<t.dy<<","<<t.energy;
 for(auto m:{t.eye,t.gem,t.red,t.glow})csv<<","<<m.u()<<","<<m.v()<<","<<m.n;csv<<"\n";
 swap(a,b);
 }
 ofstream out("src/measured.h");out<<"#pragma once\nstruct Observation{float dx,dy,luma,ex,ey,cx,cy,rx,ry,gx,gy,redCount;};\nstatic constexpr Observation observations[]={\n";
 for(int i=0;i<F;i++){auto&t=frames[i];out<<"{"<<t.dx<<","<<t.dy<<","<<int(t.energy*10)<<",";
 for(auto m:{t.eye,t.gem,t.red,t.glow})out<<int(round(m.u()*10000))<<","<<int(round(m.v()*10000))<<",";out<<int(t.red.n)<<"},\n";}out<<"};\n";
 cout<<F<<" observations\n";
}
