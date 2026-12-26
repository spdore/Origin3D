#define FIT_LOBES
#include "image.h"
#include "optical_profile.h"
// Nonlinear spatial profiles with linear per-channel energy. Fit only the
// amplitudes; no video or raster fields are consumed by the runtime.
int main()try{
 ifstream src("work/source.yuv",ios::binary);
 if(!src)throw runtime_error("work/source.yuv");
 ofstream out("work/optical_keys.h"),report("reports/optical.csv");
 report<<"frame,samples,RGB_MAE\n";
 out<<"#pragma once\nstatic constexpr FlareKey emissionKeys[]={\n"<<fixed<<setprecision(6);
 vector<Byte> nv(Raw);
 struct Sample{int x,y;array<float,components> a;};
 vector<Sample> samples;
 constexpr int n=components;
 double gram[n][n]={};
 for(int j=1;j<H;j+=4)for(int i=1;i<W;i+=4){
 if(j<91&&(i<180||i>943))continue;
 float x=((i+.5f)/W-.5f)*16/9,y=(j+.5f)/H-.5f;
 if(abs(abs(x)-.142f)<.066f&&y>-.122f&&y<.033f)continue;
 if(y>.428f&&x>.513f)continue;
 Sample q{i,j};
 for(int k=0;k<n;k++){
 auto&l=lobes[k];
 float a=(x-l.x)/l.width,b=(y-l.y)/l.height;
 q.a[k]=exp2f(-a*a-b*b);}
 for(int k=0;k<n;k++)for(int l=0;l<n;l++)gram[k][l]+=q.a[k]*q.a[l];
 samples.push_back(q);}
 auto read=[&](int i,int j){
 int uv=N+W*(j/2)+(i&~1);U c=referenceRGB(nv[j*W+i],nv[uv],nv[uv+1]);
 return V{float(c&255),float((c>>8)&255),float((c>>16)&255)}/255.f;};
 double previous[n][3]={};
 for(int f=3551;f<=3851;f+=5){
 int frame=min(f,3849);
 src.seekg(I(frame)*Raw);
 if(!src.read((char*)nv.data(),Raw))throw runtime_error("title frame");
 double a[n][n+3]={};
 for(auto&smp:samples){
 auto c=read(smp.x,smp.y);
 for(int i=0;i<n;i++){
 double v=smp.a[i];a[i][n]+=c.x*v;a[i][n+1]+=c.y*v;a[i][n+2]+=c.z*v;}}
 for(int i=0;i<n;i++){
 for(int j=0;j<n;j++)a[i][j]=gram[i][j];
 double v=gram[i][i]*.000042+.0337;
 a[i][i]+=v;for(int k=0;k<3;k++)a[i][n+k]+=.71*v*previous[i][k];}
 for(int i=0;i<n;i++){
 double pivot=a[i][i];for(int j=i;j<n+3;j++)a[i][j]/=pivot;
 for(int j=0;j<n;j++)if(i!=j){double r=a[j][i];for(int k=i;k<n+3;k++)a[j][k]-=r*a[i][k];}}
 out<<"{"<<frame<<",{";
 V amp[n];
 for(int i=0;i<n;i++){
 amp[i]={float(a[i][n]),float(a[i][n+1]),float(a[i][n+2])};
 for(int k=0;k<3;k++)previous[i][k]=a[i][n+k];
 out<<"{"<<amp[i].x<<"f,"<<amp[i].y<<"f,"<<amp[i].z<<"f},";}
 out<<"}},\n";
 double error=0;
 for(auto&s:samples){
 V sum{};for(int j=0;j<n;j++)sum=sum+amp[j]*s.a[j];
 V delta=V{sat(sum.x),sat(sum.y),sat(sum.z)}-read(s.x,s.y);
 error+=abs(delta.x)+abs(delta.y)+abs(delta.z);}
 report<<frame<<","<<samples.size()<<","<<error*85/samples.size()<<"\n";}
 out<<"};\n";if(!out||!report)throw runtime_error("calibration output");
 cout<<"Fit 24 optical lobes on "<<samples.size()<<" samples per key"<<endl;return 0;
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
