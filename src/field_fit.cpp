#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include "scene.h"
#include "gpu.h"
#include "exposure.h"
namespace inverse {
constexpr int res=field::dim,area=res*res,length=2*area,slots=field::slots;
using Grid=array<V,length>;
using Packed=array<U,length>;
inline V rgb(U c){return {float(c&255),float(c>>8&255),float(c>>16&255)};}
float norm(V v){return abs(v.x)+abs(v.y)+abs(v.z);}
int category(U uv){int k=int((uv>>16)&255);return k<slots?k:0;}
struct Entry{
 unsigned short ids[8];
 float basis[8],confidence;
 V predicted;
 int frame;
 void set(int offset,U xy){
 float x=(xy&255)*((res-1)/255.f),y=(xy>>8&255)*((res-1)/255.f);
 int i=min(int(x),res-2),j=min(int(y),res-2);
 x-=i;y-=j;
 int k=i+res*j+(offset?area:0);
 for(int f=0;f<4;f++){
 ids[offset+f]=static_cast<unsigned short>(k+(f&1)+(f>>1)*res);
 basis[offset+f]=(f&1?x:1-x)*(f>>1?y:1-y);}}
};
struct Samples{
 vector<Entry> v;
 void gather(int f,U uv,U d,U lo,U hi,U target,float boundary){
 V rendered=rgb(lo),difference=rgb(target)-rendered,gradient=(rgb(hi)-rendered)/.89f;
 float avg=dot(gradient,{.31f,.558f,.132f});
 if(avg<3.f||avg>132.f)return;
 // The Jacobian is measured after all display transforms. Tie chroma to
 // the luminance estimate, especially across refraction and fine detail.
 float scale=clamp(avg,9.f,74.f);
 float net=dot(difference,{.299f,.587f,.114f});
 float lift=net/scale;
 auto chan=[&](float delta,float grad){
 float byChannel=delta/clamp(.74f*grad+.26f*scale,7.5f,90.f);
 float spread=.433f+.174f*sat(abs(net)/91.f);
 return lift+clamp(.731f*(byChannel-lift),-spread,spread);};
 V light{chan(difference.x,gradient.x),chan(difference.y,gradient.y),chan(difference.z,gradient.z)};
 auto trim=[](float k){return clamp(k,-3.2f,4.7f);};
 Entry a{};a.frame=f;a.predicted={trim(light.x),trim(light.y),trim(light.z)};
 a.confidence=boundary*min(1.47f,scale/23.f)/(1+.09f*abs(lift));
 a.set(0,uv);a.set(4,d);v.push_back(a);}
 Packed fit(int id){
 Grid values{},grad{};array<float,length> mass{};Packed result;result.fill(field::zero);
 if(v.size()<113)return result;
 bool sky=id==31,glass=id>=22&&id<=27;
 // Screened-Poisson regularisation in two independent domains. Fit one
 // UV field (static shading) and one directional field (moving lobes).
 // A peri-UV derivative penalty suppresses compression-block texture.
 for(int pass=0;pass<17;pass++){
 grad.fill({});mass.fill(0.f);
 for(auto&sample:v){
 auto*a=sample.ids;auto*b=sample.basis;
 V g{};
 for(int i=0;i<8;i++)g=g+values[a[i]]*b[i];
 V diff=sample.predicted-g;
 float q=dot(diff,diff);
 float w=sample.confidence/sqrtf(1+(pass<3?.16f:.56f)*q);
 for(int i=0;i<8;i++){
 float weight=b[i]*w;
 grad[a[i]]=grad[a[i]]+diff*weight;
 mass[a[i]]+=weight;}}
 Grid fresh{};
 for(int j=0;j<length;j++){
 bool angular=j>=area;
 int x=j%res,y=(j%area)/res;
 V center=values[j],smooth{};
 auto add=[&](int k){smooth=smooth+values[k]-center;};
 bool wrap=!angular&&!glass&&id!=31;
 if(x>0)add(j-1);else if(wrap)add(j+res-2);
 if(x<res-1)add(j+1);else if(wrap)add(j-res+2);
 if(y>0)add(j-res);
 if(y<res-1)add(j+res);
 float kappa=pass<5?1.37f:1.f;
 float weight=min(float(v.size())/area,375.f);
 float penalty=angular?(.081f*weight+3.16f):(.117f*weight+6.37f);
 if(glass&&!angular)penalty*=1.8f;
 penalty*=kappa;
 float ridge=.023f*mass[j]+weight*.004f+1.5f;
 if(angular&&glass)ridge*=1.17f;
 if(!angular&&sky)ridge*=8.53f;
 V change=(grad[j]+smooth*penalty-center*ridge)*(.695f/(mass[j]+4*penalty+ridge));
 V candidate=center+change;
 float limit=angular?(sky?1.412f:1.977f):(sky?.74f:1.816f);
 auto bound=[&](float a){return clamp(a,-limit,limit);};
 fresh[j]={bound(candidate.x),bound(candidate.y),bound(candidate.z)};}
 values=fresh;}
 for(int j=0;j<length;j++)result[j]=field::encode(values[j]*.951f);
 return result;}
};
struct Acc{
 I count=0,abs=0;
 void record(U img,U truth){
 V delta=rgb(img)-rgb(truth);
 count++;abs+=I(norm(delta));}
 double mae()const{return double(abs)/(3*max<I>(1,count));}
};
struct Job{
 int w,h,step;
 Scene sc;Renderer gpu;
 ifstream source{"work/source.yuv",ios::binary};
 ofstream out{"work/field_keys.h"},summary{"reports/field-summary.csv"},log{"reports/field-fit.csv"};
 vector<Byte> bytes=vector<Byte>(Raw);
 vector<U> truth,id,ref,baseline,sweep,trial;
 Job(int width,int stride):w(width),h(w*9/16),step(stride),gpu(w,h,sc.b,1536),truth(w*h){
 if(!source||!out||!summary||!log||step<2)throw runtime_error("filesystem or stride");
 ComPtr<IDXGIDevice> dev;if(SUCCEEDED(gpu.d.As(&dev)))dev->SetGPUThreadPriority(-5);
 out<<"#pragma once\nstatic constexpr Sample charts[]={{0,0,{}},\n";
 log<<"shot,chart,samples,validation_pixels,mae_base,mae_trial,accepted\n";
 summary<<"shot,first,last,train_frames,validation_frames,selected,mae_base,mae_trial,mae_final\n";
 }
 void read(int f){
 sc.evaluate(float(f));
 source.seekg(I(f)*Raw);
 if(!source.read((char*)bytes.data(),Raw))throw runtime_error("reference");
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
 int x=(i*2+1)*W/(2*w),y=(j*2+1)*H/(2*h),k=N+y/2*W+(x&~1);
 truth[j*w+i]=y<90&&(x<176||x>=950)?0xffffffffu:referenceRGB(bytes[y*W+x],bytes[k],bytes[k+1])&0xffffffu;}}
 void image(int f,vector<U>&dest,int mode,int active,float probe=0){
 gpu.overrideCharts=active;gpu.lightSweep=probe;gpu.render(sc.b,sc.cam,sc.light,float(f),mode);gpu.pixels(dest);}
 void save(int shot,int id,const Packed&keys){
 out<<"{"<<shot<<","<<id<<",{\n";
 for(int j=0;j<length;j++){
 if(keys[j]==field::zero)out<<"zero,";
 else out<<"0x"<<hex<<keys[j]<<dec<<",";
 if((j&15)==15)out<<"\n";}
 out<<"}},\n";}
 void runScene(int m){
 int a=edits[m],b=edits[m+1],train=0,test=0;
 vector<Samples> sets(slots);vector<Packed> sol(slots);
 int fraction=m==15?2:3;
 for(int f=a;f<b;f+=step){
 read(f);image(f,id,8,0);image(f,ref,7,0);image(f,baseline,0,0);image(f,sweep,0,0,.89f);
 for(int y=1;y<h-1;y++)for(int x=1+(y+train)%fraction;x<w-1;x+=fraction){
 int k=y*w+x;
 if(truth[k]==0xffffffffu)continue;
 int i=category(id[k]);if(!i)continue;
 if(i==31&&(x+y+train)%5)continue;
 if(category(id[k-1])!=i||category(id[k+1])!=i||category(id[k-w])!=i||category(id[k+w])!=i)continue;
 float edge=norm(rgb(truth[k-1])-rgb(truth[k+1]))+norm(rgb(truth[k-w])-rgb(truth[k+w]));
 if(!isfinite(edge))continue;
 sets[i].gather(f,id[k],ref[k],baseline[k],sweep[k],truth[k],.29f+.71f/(1+.00373f*edge));}
 train++;}
 int n=0;
 for(int j=1;j<slots;j++){sol[j]=sets[j].fit(j);gpu.upload(m,j,sol[j].data());n+=int(sets[j].v.size());}
 if(!n)return;
 Acc orig[slots],candidate[slots],t0,t1,t2;array<bool,slots>use{};
 for(int f=a+step/2;f<b;f+=step){
 read(f);image(f,id,8,0);image(f,baseline,0,0);image(f,trial,0,1);
 for(int k=0;k<w*h;k++)if(truth[k]!=0xffffffffu){
 int j=category(id[k]);
 orig[j].record(baseline[k],truth[k]);candidate[j].record(trial[k],truth[k]);
 t0.record(baseline[k],truth[k]);t1.record(trial[k],truth[k]);}
 test++;}
 Packed empty;empty.fill(field::zero);
 int selected=0;
 for(int j=1;j<slots;j++){
 auto count=sets[j].v.size();
 use[j]=count>279&&orig[j].count>950&&orig[j].mae()>candidate[j].mae()+.14;
 if(use[j])selected++;else gpu.upload(m,j,empty.data());
 if(orig[j].count)log<<m<<","<<j<<","<<count<<","<<orig[j].count<<","<<orig[j].mae()<<","<<candidate[j].mae()<<","<<use[j]<<"\n";}
 if(!test)return;
 for(int f=a+step/2;f<b;f+=step){
 read(f);image(f,trial,0,1);
 for(int k=0;k<w*h;k++)if(truth[k]!=0xffffffffu)t2.record(trial[k],truth[k]);}
 if(t2.mae()>t0.mae()-.044){t2=t0;selected=0;}
 if(selected)for(int j=1;j<slots;j++)if(use[j])save(m,j,sol[j]);
 summary<<m<<","<<a<<","<<b-1<<","<<train<<","<<test<<","<<selected<<","<<t0.mae()<<","<<t1.mae()<<","<<t2.mae()<<endl;
 cout<<a<<" sample count "<<n<<" retained "<<selected<<" held frames "<<test<<" MAE "<<t0.mae()<<" -> "<<t2.mae()<<endl;}
 void run(int only){
 for(int m=0;m+1<int(size(edits));m++){
 if((only>=0&&only!=m)||!exposure::story(edits[m]))continue;
 runScene(m);}
 out<<"};\n";out.flush();if(!out||!summary||!log)throw runtime_error("output");}
};
}
int main(int argc,char**argv)try{
 inverse::Job job(argc>1?atoi(argv[1]):512,argc>2?atoi(argv[2]):5);
 job.run(argc>3?atoi(argv[3]):-1);return 0;
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
