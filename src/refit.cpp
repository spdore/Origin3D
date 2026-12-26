#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include "scene.h"
#include "gpu.h"
#include <thread>

// Inverse graphics fitting. Observe our own full lit 3D render, rendered with the
// same shaders as the player. Neither the reference nor trial rasters are stored
// in the runtime table. All optimization variables have physical/optical roles.
struct Probe {
 float y,red,blue,sky,energy;
 static Probe decode(float r,float g,float b){
 float y=.25f*r+.569f*g+.181f*b;
 float blue=s(-4,21,b-r)*s(-14,7,b-g);
 float sky=s(92,164,y)*max(blue,s(172,212,y)*s(-16,-1,b-g));
 return {y,r-g,b-g,sky,s(97,162,g)*s(17,67,g-r)*s(-28,2,g-b)};
 }
 static Probe from(U c){return decode(float(c&255),float((c>>8)&255),float((c>>16)&255));}
};
struct PhotoLoss {
 Scene scene;Renderer renderer;
 vector<Probe> target;
 vector<Byte> raw=vector<Byte>(Raw);ifstream file{"work/source.yuv",ios::binary};
 vector<U> rgb;
 int width,height,index=0,tests=0;
 bool lock=false,face=false;
 Marks tracks{0};
 PhotoLoss(int w):renderer(w,w*9/16,scene.b,512),width(w),height(w*9/16){
 ComPtr<IDXGIDevice> scheduler;
 if(SUCCEEDED(renderer.d.As(&scheduler)))scheduler->SetGPUThreadPriority(-4);
 if(!file)throw runtime_error("reference is needed for offline calibration");
 }
 void sample(int frame){
 index=frame;file.seekg(I(frame)*Raw);
 if(!file.read((char*)raw.data(),Raw))throw runtime_error("reference frame");
 tracks=Marks(float(frame));lock=frame>=2879&&frame<3086;face=frame>=2080&&frame<2210;
 target.resize(width*height);
 for(int y=0;y<height;y++)for(int x=0;x<width;x++){
 int u=int((x+.5f)*W/width),v=int((y+.5f)*H/height);
 float r=0,g=0,b=0;
 for(int j:{-2,0,2})for(int k:{-2,0,2}){
 int cx=clamp(u+k,0,W-1),cy=clamp(v+j,0,H-1);
 int uv=N+cy/2*W+(cx&~1);U c=referenceRGB(raw[cy*W+cx],raw[uv],raw[uv+1]);
 r+=c&255;g+=c>>8&255;b+=c>>16&255;}
 target[x+y*width]=Probe::decode(r/9,g/9,b/9);
 }}
 float operator()(const Correction& p){
 ++tests;
 scene.evaluate(float(index),0,0,0,&p);
 renderer.render(scene.b,scene.cam,scene.light,float(index));renderer.pixels(rgb);
 float all=0,object=0,grad=0;
 float skyWeight=lock?39.f:face?29.f:17.f;
 float strength=lock?31.f:5.f;
 for(int y=0;y<height;y++){
 float a=0,b=0;
 for(int x=0;x<width;x++){
 if(y*H<90*height&&(x*W<176*width||x*W>=950*width))continue;
 int z=y*width+x;
 Probe q=Probe::from(rgb[z]);auto&t=target[z];float v=q.y-t.y;
 all+=min(148.f,abs(v))+.171f*(abs(q.red-t.red)+abs(q.blue-t.blue));
 object+=skyWeight*abs(q.sky-t.sky)+strength*abs(q.energy-t.energy);
 grad+=min(48.f,abs((q.y-a)-(t.y-b)));a=q.y;b=t.y;
 }}
 float loss=(all+object+.143f*grad)/(width*height);
 auto mark=[&](V world,V ref,float strength){
 if(ref.x<0)return;
 V delta=scene.cam.project(world)-ref;
 float x=delta.x*1.7777778f,y=delta.y;
 loss+=strength*min(.27f,sqrtf(.0005f+x*x+y*y)-.02236f);};
 if(face){
 mark(scene.hero.gemPoint,tracks.gem,65);
 if(index>=2121)mark(scene.hero.eyePoint,tracks.eye,60);
 }else if(lock){
 if(index>2906){
 V target=LensSolver::eyeTarget(float(index),tracks);
 V d=scene.cam.project(scene.hero.eyePoint)-target;
 loss+=s(2906,2912,float(index))*(74.f*max(0.f,abs(d.x)-.016f)+47.f*max(0.f,abs(d.y)-.018f));
 V hold=scene.cam.project(scene.monster.grip);
 loss+=29*max(0.f,abs(hold.x-.449f)-.328f)+19*max(0.f,abs(hold.y-.04f)-.27f);
 float handLoss=0;
 for(int j=0;j<2;j++)handLoss+=max(0.f,len(scene.hero.wrists[j]-scene.monster.grip)-2.79f);
 loss+=handLoss*6.5f;}
 if(tracks.glow.x>0&&index>2941)mark(scene.monster.grip,tracks.glow,8.f);}
 return loss;
 }
};
struct Candidate{int f;Correction x;float base=0,old=0,loss=0;};
static constexpr int order[]={5,6,3,2,0,1,4,8,9,10,13,14,17,15,16,11,12,7};
struct Refit{
 PhotoLoss& test;
 vector<Candidate> keys;
 int first,end,spacing,levels;
 string folder;
 Refit(PhotoLoss&test,int begin,int last,int stride,int passes):test(test),first(begin),end(last),spacing(stride),levels(passes){
 folder="pose-"+to_string(begin);
 for(int i=first;i<end;i+=stride)keys.push_back({i});
 if(keys.back().f!=end-1)keys.push_back({end-1});}
 float lambda(int k){
 if(k==7)return .38f;
 if(k<=6)return test.lock?.71f:.945f;
 return .455f;
 }
 float limit(int k){
 if(test.face&&k!=7)return .57f;
 if(k==7)return 1.73f;
 if(k==2||k==3)return 1.49f;
 return test.lock?1.31f:1.25f;}
 void solve(){
 auto start=Clock::now();float score0=0,score1=0;
 Correction neutral{};
 for(int i=0;i<int(keys.size());i++){
 auto&c=keys[i];test.sample(c.f);
 c.base=test(neutral);score0+=c.base;
 const Correction last=i?keys[i-1].x:neutral;
 bool dynamic=test.lock;
 float inertia=dynamic?.64f:1.43f;
 if(first>=325&&end<=359)inertia=3.f;
 auto penalize=[&](const Correction& x,float loss){
 for(int k=0;k<Correction::dims;k++){
 float d=x[k]-last[k];
 loss+=lambda(k)*(x[k]*x[k]+(i>0?inertia*2.3f*d*d:0));}
 return loss;};
 auto measure=[&](const Correction&x){return penalize(x,test(x));};
 c.x=last;float best=measure(c.x);
 if(penalize(neutral,c.base)<best){best=penalize(neutral,c.base);c.x=neutral;}
 for(int it=0;it<levels;it++){
 float step=(i>0?.654f:.846f)*powf(.585f,float(it));
 for(int k:order){
 if(!dynamic&&k>7)continue;
 if(test.face&&k<7&&c.f>2120)continue;
 if(k<7&&c.f>=1745&&c.f<1950)continue;
 if(c.f>=941&&c.f<1092)continue;
 Correction origin=c.x;
 float delta=k==7?step*1.56f:step;
 float L=limit(k);
 for(int side:{-1,1}){
 Correction v=origin;v[k]=clamp(origin[k]+side*delta,-L,L);
 if(v[k]==origin[k])continue;
 float trial=measure(v);
 if(trial<best){best=trial;c.x=v;}
 }
 }}
 c.old=test(c.x);
 if(!(i%12))cout<<c.f<<" / "<<end<<"   "<<c.base<<" to "<<c.old<<"  "<<test.tests<<" tests "<<chrono::duration<double>(Clock::now()-start).count()<<"s"<<endl;
 }
 // Symmetric filtering removes the one-sided bias of frame-to-frame prediction.
 vector<Correction> filtered(keys.size());
 for(int i=0;i<int(keys.size());i++){
 auto&c=keys[i];
 float total=0;
 for(int j=max(0,i-4);j<=min(i+4,int(keys.size()-1));j++){
 float t=bell(float(keys[j].f-c.f)/max(spacing*1.13f,test.lock?3.1f:6.5f));
 total+=t;
 for(int k=0;k<Correction::dims;k++)filtered[i][k]+=keys[j].x[k]*t;}
 for(float&v:filtered[i].x)v/=total;}
 ofstream out("work/"+folder+".part");out<<fixed<<setprecision(6);
 ofstream report("reports/"+folder+".csv");
 report<<"frame,base_loss,raw_loss,filtered_loss\n";
 for(int i=0;i<int(keys.size());i++){
 auto&c=keys[i];c.x=filtered[i];test.sample(c.f);c.loss=test(c.x);score1+=c.loss;
 report<<c.f<<","<<c.base<<","<<c.old<<","<<c.loss<<"\n";
 out<<"{"<<c.f<<","<<first<<",{{";
 for(float v:c.x.x)out<<v<<"f,";
 out<<"}}},\n";}
 cout<<"Shot ["<<first<<","<<end<<") "<<keys.size()<<" keys, mean loss "<<score0/keys.size()<<" to "<<score1/keys.size()<<"  "<<test.tests<<" views, "<<chrono::duration<double>(Clock::now()-start).count()<<" s"<<endl;
 }
};
int main(int argc,char**argv)try{
 auto read=[&](int j,int fallback){return j<argc?atoi(argv[j]):fallback;};
 int first=read(1,2879),end=read(2,3086),stride=read(3,3),passes=read(4,4),width=read(5,144);
 if(first>=end||first<0||end>F||stride<1||passes<1||width<32)throw runtime_error("range");
 PhotoLoss metric(width);Refit fit(metric,first,end,stride,passes);
 fit.solve();return 0;
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
