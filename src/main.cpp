#include <windows.h>
#include <d3d11.h>
#include "scene.h"
#include "gpu.h"
#include "metrics.h"
#include "grade_fit.h"
#include "trace.h"
int main(int argc,char**argv)try{
 string op=argc>1?argv[1]:"help";
 auto i=[&](int j,int v){return argc>j?atoi(argv[j]):v;};
 auto val=[&](int j,float v){return argc>j?float(atof(argv[j])):v;};
 int w=i(3,960),h=(op=="scan"&&w==W)?H:w*9/16;
 Scene sc;
 if(op=="pose"){
 for(int j=2;j<argc;j++){
 float f=val(j,0);sc.evaluate(f);
 auto emit=[&](const char*tag,V p){V q=sc.cam.project(p);cout<<" "<<tag<<int(roundf(320*q.x))<<","<<int(roundf(180*q.y))<<"/"<<int(roundf(q.z));};
 auto&k=sc.monster;auto&h=sc.hero;
 cout<<int(f);
 emit("E",k.orbits[1]);emit("U",k.upperLip);emit("J",k.mandibleTip);emit("H",k.tip);emit("N",k.headBase);emit("S",k.shoulders[1]);emit("A",k.forearm[1]);emit("B",k.forearm[0]);emit("eye",h.eyePoint);emit("G",h.gemPoint);emit("R",h.shoulder[1]);cout<<" v"<<sc.cam.fov<<endl;}
 return 0;}
 if(op=="fingers"){
 for(int j=2;j<argc;j++){
 float f=val(j,0);sc.evaluate(f);cout<<f;
 for(int k=0;k<5;k++){
 V q=sc.cam.project(sc.hero.leftPads[k]);V p={q.x*352,q.y*198,0};V t=Fingers::target(f,k);
 cout<<" "<<int(roundf(p.x))<<","<<int(roundf(p.y))<<"("<<int(roundf(len(p-t)))<<")";}
 V w=sc.cam.project(sc.hero.wrists[0]);
 cout<<" wrist "<<w.x*352<<","<<w.y*198<<endl;}
 return 0;}
 if(op=="probe"){
 for(int j=2;j<argc;j++){
 float f=val(j,0);sc.evaluate(f);
 auto hit=trace(sc.b,sc.cam,.5,.5);
 V p=sc.cam.eye;
 cout<<f<<" eye "<<p.x<<","<<p.y<<","<<p.z<<" hit "<<(hit.shape<0?"sky":sc.b.shapes[hit.shape].name)<<" material "<<hit.material<<" z "<<hit.z<<endl;}
 return 0;}
 Renderer gpu(w,h,sc.b,(op=="bench"||op=="scan")?i(7,2048):2048);vector<U>pixels;ComPtr<IDXGIDevice> scheduler;if(SUCCEEDED(gpu.d.As(&scheduler)))scheduler->SetGPUThreadPriority(-3);
 if(op=="equiv"){
 Renderer wide(w,h,sc.b,2048,false);
 ComPtr<IDXGIDevice> low;if(SUCCEEDED(wide.d.As(&low)))low->SetGPUThreadPriority(-3);
 gpu.topology.save(sc.b,"reports/index-layout.csv");
 auto&before=wide.topology;auto&after=gpu.topology;
 cout<<"index bytes "<<before.indexBytes<<" -> "<<after.indexBytes<<", static vertex bytes "<<before.staticBytes<<" -> "<<after.staticBytes<<", streamed per pose "<<after.poseBytes<<endl;
 vector<U> reference;
 uint64_t total=0,mismatch=0;
 ofstream csv("reports/equivalence.csv");
 csv<<"frame,pixels,changed,draws32,draws16,triangles\n";
 for(int frame=0;frame<F;frame+=max(1,i(2,1))){
 sc.evaluate(float(frame));
 wide.render(sc.b,sc.cam,sc.light,float(frame));
 gpu.render(sc.b,sc.cam,sc.light,float(frame));
 wide.pixels(reference);gpu.pixels(pixels);
 if(reference.size()!=pixels.size()||gpu.triangles!=wide.triangles)throw runtime_error("draw mismatch");
 unsigned changed=0;for(size_t j=0;j<pixels.size();j++)changed+=pixels[j]!=reference[j];
 total+=pixels.size();mismatch+=changed;
 csv<<frame<<","<<pixels.size()<<","<<changed<<","<<wide.calls<<","<<gpu.calls<<","<<gpu.triangles<<"\n";
 if(frame%600==0)cout<<frame<<"  differences "<<mismatch<<endl;}
 cout<<"RGBA8 sample pairs "<<total<<" differences "<<mismatch<<endl;
 return mismatch?2:0;}
 if(op=="fit"){gpu.ungraded=true;calibration::fit(sc,gpu,i(2,6));}
 if(op=="bench")Stopwatch{gpu}.bench(sc,i(2,900),i(4,1745),i(5,3480),i(6,0),argc>8?argv[8]:"reports/bench.csv");
 if(op=="scan")Inspect{gpu}.scan(sc,i(4,0),i(5,F),i(2,1),argc>6?argv[6]:"reports/scan.csv");
 if(op=="sheet"){
 int nx=i(2,4),ny=(argc-4+nx-1)/nx;
 vector<U>sheet(w*h*nx*ny);
 for(int j=4;j<argc;j++){float f=val(j,0);sc.evaluate(f);gpu.render(sc.b,sc.cam,sc.light,f);gpu.pixels(pixels);
 for(int y=0;y<h;y++)memcpy(sheet.data()+((j-4)/nx*h+y)*nx*w+(j-4)%nx*w,pixels.data()+w*y,w*4);}
 bitmap("work/check.bmp",sheet.data(),nx*w,ny*h);}
 if(op=="series"){for(int j=4;j<argc;j++){float f=val(j,0);sc.evaluate(f);gpu.render(sc.b,sc.cam,sc.light,f);gpu.pixels(pixels);bitmap("work/g"+string(argv[j])+".bmp",pixels.data(),w,h);V a=sc.cam.project(sc.hero.eyePoint),c=sc.cam.project(sc.hero.gemPoint);cout<<f<<"  eye "<<a.x<<" "<<a.y<<"  gem "<<c.x<<" "<<c.y<<"  lens "<<sc.cam.fov<<" "<<sc.cam.roll<<" "<<sc.cam.shiftX<<" "<<sc.cam.shiftY<<endl;}}
 if(op=="study"||op=="frame"){
 float frame=val(2,2175);int study=op=="study"?i(2,1):0;
 sc.evaluate(frame,study,val(5,0),val(6,0));
 gpu.render(sc.b,sc.cam,sc.light,frame,i(4,0));gpu.pixels(pixels);
 string file=argc>7?argv[7]:"work/view.bmp";bitmap(file,pixels.data(),w,h);
 cout<<gpu.instances<<" instances, "<<gpu.calls<<" draw calls, "<<gpu.triangles<<" triangles with depth pass"<<endl;
 }return 0;
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
