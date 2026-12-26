#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include "scene.h"
#include "gpu.h"
#include <thread>
using namespace radiance;
namespace solveLight{
struct System {
 double a[bands][bands+1]{};
 void add(const Basis& b,double delta,double slope){
 if(slope<3||slope>117)return;
 double weight=slope/sqrt(1+.00041*delta*delta);
 for(int i=0;i<bands;++i){
 double w=b[i]*weight;
 for(int j=0;j<=i;++j)a[i][j]+=w*slope*b[j];
 a[i][bands]+=w*delta;
 }}
 Basis finish(double n,int type){
 for(int i=0;i<bands;++i){
 // Ridge prior penalises high-frequency directional corrections on
 // poorly constrained or intermittent surfaces.
 a[i][i]+=(12100+n*(type==7?18:32))*(i==0?1:i<4?2.1:4.5);
 for(int j=0;j<i;++j)a[j][i]=a[i][j];}
 for(int i=0;i<bands;++i){
 double w=1/a[i][i];
 for(int j=i;j<=bands;++j)a[i][j]*=w;
 for(int k=0;k<bands;++k)if(k!=i){
 double w=a[k][i];for(int j=i;j<=bands;++j)a[k][j]-=a[i][j]*w;}}
 Basis out{};
 for(int i=0;i<bands;++i)out[i]=float(a[i][bands]);return out;}
};
struct Cluster {
 System rgb[3];int n=0;
 void push(U light,U brighter,U truth,U direction){
 auto b=basis(unproject(direction));
 for(int i=0;i<3;++i){
 double c=light&255;
 rgb[i].add(b,(truth&255)-c,((brighter&255)-c)*2.);
 light>>=8;brighter>>=8;truth>>=8;}
 n++;}
 void fit(Field&next,int id){
 if(n<100)return;
 auto r=rgb[0].finish(n,id),g=rgb[1].finish(n,id),b=rgb[2].finish(n,id);
 for(int i=0;i<bands;i++){
 V val{r[i],g[i],b[i]};
 float y=dot(val,{.299f,.587f,.114f});
 float chroma=i?.135f:.25f;
 float limit=i?(id==7?.746f:.889f):(id==7?.713f:1.16f);
 auto shrink=[&](float v){return .926f*clamp(y+clamp((v-y)*.59f,-chroma,chroma),-limit,limit);};
 next[id*bands+i]={{shrink(val.x),shrink(val.y),shrink(val.z)},1.f};}}
};
int category(U v){return int((v>>16)&255);}
int error(U a,U b){int e=0;for(int c=0;c<3;c++){e+=abs(int(a&255)-int(b&255));a>>=8;b>>=8;}return e;}
struct Estimator{
 Scene sc;Renderer gpu;
 int w,h,step;
 ifstream src{"work/source.yuv",ios::binary};
 ofstream log{"reports/radiance.csv"},retained{"reports/radiance-validation.csv"},file{"work/radiance_keys.h"};
 vector<Byte> bytes=vector<Byte>(Raw);
 vector<U> lit,high,tag,ref;
 Estimator(int width,int jump):gpu(width,width*9/16,sc.b,1536),w(width),h(width*9/16),step(jump),ref(w*h){
 if(!src||!log||!retained||!file)throw runtime_error("I/O");
 ComPtr<IDXGIDevice> scheduler;if(SUCCEEDED(gpu.d.As(&scheduler)))scheduler->SetGPUThreadPriority(-4);
 log<<"shot,start,finish,observations,unseen_pixels,mae_before,mae_after,accepted\n";
 retained<<"shot,start,end,fit_frames,test_frames,mae_before,mae_candidate,mae_retained\n";
 file<<"#pragma once\nstatic constexpr LightKey keys[]={{0,0,{}},\n"<<fixed<<setprecision(6);}
 void read(int f){
 src.seekg(I(f)*Raw);if(!src.read((char*)bytes.data(),Raw))throw runtime_error("source");
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
 int i=(x*2+1)*W/(2*w),j=(y*2+1)*H/(2*h),uv=N+j/2*W+(i&~1);
 ref[y*w+x]=j<90&&(i<176||i>=950)?0xffffffffu:referenceRGB(bytes[j*W+i],bytes[uv],bytes[uv+1])&0xffffffu;}}
 void draw(int f,const Field&field,int pass,vector<U>&o){
 gpu.environment=&field;gpu.render(sc.b,sc.cam,sc.light,float(f),pass);gpu.pixels(o);gpu.environment=nullptr;}
 void evaluate(int m){
 int a=edits[m],b=edits[m+1],fit=0,test=0;
 Cluster clusters[classes];Field base{},bright{},trial{},best{};
 for(int id=1;id<classes;id++)bright[id*bands]={white*.5f,1.f};
 for(int f=a;f<b;f+=step){
 read(f);sc.evaluate(float(f));draw(f,base,0,lit);draw(f,bright,0,high);draw(f,base,7,tag);
 for(int k=w+1;k<(h-1)*w-1;k+=2){
 if(ref[k]==0xffffffffu)continue;
 int id=category(tag[k]);if(!id||id>=classes)continue;
 if(id!=category(tag[k-1])||id!=category(tag[k+1])||id!=category(tag[k-w])||id!=category(tag[k+w]))continue;
 clusters[id].push(lit[k],high[k],ref[k],tag[k]);}
 fit++;}
 for(int i=1;i<classes;i++)clusters[i].fit(trial,i);
 double n[classes]{},low[classes]{},cand[classes]{};
 for(int f=a+step/2;f<b;f+=step){
 read(f);sc.evaluate(float(f));draw(f,base,0,lit);draw(f,trial,0,high);draw(f,base,7,tag);
 for(int k=0;k<w*h;k++)if(ref[k]!=0xffffffffu){
 int id=category(tag[k]);if(id>=classes)id=0;
 n[id]+=3;low[id]+=error(lit[k],ref[k]);cand[id]+=error(high[k],ref[k]);}
 test++;}
 double s=0,v=0,t=0;
 for(int i=0;i<classes;i++)if(n[i]){
 s+=low[i];v+=cand[i];t+=n[i];
 bool accept=i>0&&n[i]>333&&trial[i*bands].w>0&&cand[i]+.057*n[i]<low[i];
 if(accept)for(int k=0;k<bands;k++)best[i*bands+k]=trial[i*bands+k];
 log<<m<<","<<a<<","<<i<<","<<clusters[i].n<<","<<int(n[i]/3)<<","<<low[i]/n[i]<<","<<cand[i]/n[i]<<","<<accept<<"\n";}
 if(!test||!t)throw runtime_error("empty validation");
 // Rerender selected parameters to include their joint effect on
 // reflections, glare, anti-aliasing, neighbouring finishes and shadows.
 double q=0;
 for(int f=a+step/2;f<b;f+=step){
 read(f);sc.evaluate(float(f));draw(f,best,0,lit);
 for(int k=0;k<w*h;k++)if(ref[k]!=0xffffffffu)q+=error(lit[k],ref[k]);}
 if(q>=s)q=s;
 else for(int i=1;i<classes;i++)if(best[i*bands].w>0){
 file<<"{"<<m<<","<<i<<",{";
 for(int k=0;k<bands;k++){V u=best[i*bands+k].a;
 file<<"{"<<u.x<<"f,"<<u.y<<"f,"<<u.z<<"f},";}file<<"}},\n";}
 retained<<m<<","<<a<<","<<b-1<<","<<fit<<","<<test<<","<<s/t<<","<<v/t<<","<<q/t<<endl;
 cout<<a<<".."<<b-1<<" train "<<fit<<" validation "<<test<<" MAE "<<s/t<<" -> "<<q/t<<endl;}
 void run(){
 for(int m=0;m+1<int(size(edits));++m){
 int f=edits[m];if(f<90||f==1670||f==2210||f==3177||f>=3502)continue;
 evaluate(m);}
 file<<"};\n";file.flush();if(!file)throw runtime_error("write");}
};
}
int main(int argc,char**argv)try{
 solveLight::Estimator fit(argc>1?atoi(argv[1]):448,argc>2?atoi(argv[2]):6);fit.run();return 0;
}catch(exception&e){cerr<<e.what()<<endl;return 1;}
