#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include "scene.h"
#include "gpu.h"
#include <thread>
// Estimate shot-wise irradiance via a finite-difference linearization of the
// full lighting, atmosphere, bloom, post-processing and film curve. Each
// observation is assigned to *its visible 3D surface* by a separate ID pass.
// Two interleaved splits serve as training and shrinkage validation sets.
struct LinearFit {
 struct Axis {
 double lhs=0,rhs=0;
 void add(double forward,double delta){
 double w=1/sqrt(1+(delta*delta)/(56*56));
 lhs+=forward*forward*w;
 rhs+=forward*delta*w;
 }
 float solve(int n)const{
 return float(rhs/(lhs+(n*173.+25600))); }
 };
 struct Surface {
 Axis rgb[3];int n=0;
 void sample(U low,U high,U target){
 for(int k=0;k<3;k++){
 double c=low&255;
 double gradient=((high&255)-c)/.48;
 if(gradient>4&&gradient<123)rgb[k].add(gradient,(target&255)-c);
 low>>=8;high>>=8;target>>=8;}
 n++;}
 V gain(int material)const{
 if(n<43||material==6||material==7||material==12||material==25||material==37||material==40)return white;
 V independent{rgb[0].solve(n),rgb[1].solve(n),rgb[2].solve(n)};
 float exposure=dot(independent,{.299f,.587f,.114f});
 // Shrink the chroma difference to preserve paint identity (especially
 // silver highlights and the red suit), and bound each adjustment.
 float stop=material==63?.722f:material==31?.17f:material<=8?.335f:material==48?.367f:1.038f;
 auto solve=[&](float v){return expf(clamp(exposure+clamp((v-exposure)*.518f,-.216f,.216f),-stop,stop));};
 return {solve(independent.x),solve(independent.y),solve(independent.z)};
 }};
 Scene scene;
 Renderer g;
 int width,height,step;
 ifstream source{"work/source.yuv",ios::binary};
 ofstream csv{"reports/illumination.csv"},out{"work/response_keys.h"},compare{"reports/illumination-validation.csv"};
 vector<Byte> bytes=vector<Byte>(Raw);
 vector<U> lit,plus,tag,truth;
 LinearFit(int width,int step):g(width,width*9/16,scene.b,1024),width(width),height(width*9/16),step(step),truth(width*height){
 ComPtr<IDXGIDevice> scheduler;
 if(SUCCEEDED(g.d.As(&scheduler)))scheduler->SetGPUThreadPriority(-4);
 if(!source||!csv||!out||!compare)throw runtime_error("calibration file");
 csv<<"start,end,material,observations,R_gain,G_gain,B_gain,validation_mae_before,validation_mae_after,accepted\n";
 compare<<"start,end,train_frames,validation_frames,mae_before,mae_candidate,mae_retained\n";
 out<<"#pragma once\nstatic constexpr SurfaceGain surfaceGains[]={\n"<<fixed<<setprecision(6);
 }
 void read(int f){
 source.seekg(I(f)*Raw);if(!source.read((char*)bytes.data(),Raw))throw runtime_error("reference frame");
 for(int y=0;y<height;y++)for(int x=0;x<width;x++){
 int sx=x*W/width,sy=y*H/height;
 int k=N+sy/2*W+(sx&~1);
 truth[y*width+x]=(sy<90&&(sx<176||sx>=950))?0xffffffffu:referenceRGB(bytes[sy*W+sx],bytes[k],bytes[k+1])&0xffffffu;}
 }
 void render(int f,const SurfaceTable&modifier, int mode, vector<U>&output){
 g.manual=&modifier;g.render(scene.b,scene.cam,scene.light,float(f),mode);g.pixels(output);g.manual=nullptr;}
 void solve(int shot){
 int a=edits[shot],b=edits[shot+1];SurfaceTable unit=neutralGains(),next=unit;
 SurfaceTable high=unit;high.fill(white*expf(.48f));
 Surface surface[64];int nt=0,nv=0;
 for(int f=a;f<b;f+=step){
 scene.evaluate(float(f));read(f);
 render(f,unit,0,lit);render(f,high,0,plus);render(f,unit,6,tag);
 for(int k=width+1;k<width*(height-1)-1;k++){
 if(truth[k]==0xffffffffu)continue;
 int id=tag[k]&255;if(id>=64)throw runtime_error("invalid material");
 if(tag[k-1]!=tag[k]||tag[k+1]!=tag[k]||tag[k+width]!=tag[k]||tag[k-width]!=tag[k])continue;
 surface[id].sample(lit[k],plus[k],truth[k]);}
 nt++;}
 for(int j=0;j<64;j++)next[j]=surface[j].gain(j);
 double before[64]{},after[64]{},num[64]{};
 auto mae=[](U a,U z){int sum=0;for(int k=0;k<3;k++){sum+=abs(int(a&255)-int(z&255));a>>=8;z>>=8;}return double(sum)/3;};
 for(int f=a+step/2;f<b;f+=step){
 scene.evaluate(float(f));read(f);
 render(f,unit,0,lit);render(f,next,0,plus);render(f,unit,6,tag);
 for(int k=0;k<width*height;k++){
 if(truth[k]==0xffffffffu)continue;
 int id=tag[k]&255;if(id>=64)throw runtime_error("invalid tag");
 before[id]+=mae(lit[k],truth[k]);after[id]+=mae(plus[k],truth[k]);num[id]++;}
 nv++;}
 double a0=0,a1=0,a2=0,n=0;
 for(int j=0;j<64;j++)if(num[j]){
 V m=next[j];
 bool better=num[j]>65&&after[j]+.045*num[j]<before[j]&&len(m-white)>.003f;
 if(better)out<<"{"<<shot<<","<<j<<",{"<<m.x<<"f,"<<m.y<<"f,"<<m.z<<"f}},\n";
 csv<<a<<","<<b<<","<<j<<","<<surface[j].n<<","<<m.x<<","<<m.y<<","<<m.z<<","<<before[j]/num[j]<<","<<after[j]/num[j]<<","<<better<<"\n";
 n+=num[j];a0+=before[j];a1+=after[j];a2+=better?after[j]:before[j];}
 if(n>0){
 compare<<a<<","<<b<<","<<nt<<","<<nv<<","<<a0/n<<","<<a1/n<<","<<a2/n<<"\n";
 cout<<a<<".."<<b-1<<"  "<<nt<<" train + "<<nv<<" validation  "<<a0/n<<" to "<<a1/n<<"  retained estimate "<<a2/n<<endl;}
 }
 void run(){
 for(int i=0;i+1<int(size(edits));i++){
 int f=edits[i];if(f<90||f==1670||f==2210||f==3177||f>=3502)continue;
 solve(i);}
 out<<"};\n";out.flush();if(!out)throw runtime_error("saving surface gains");}
};
int main(int argc,char**argv)try{
 LinearFit fit(argc>1?atoi(argv[1]):384,argc>2?atoi(argv[2]):4);
 fit.run();
 return 0;
}catch(exception&e){cerr<<e.what()<<endl;return 1;}
