#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <mmsystem.h>
#include <windowsx.h>
#include <filesystem>
#include <memory>
#include "scene.h"
#include "gpu.h"
#include "trace.h"
#pragma comment(lib,"winmm")
#pragma comment(lib,"user32")
namespace fs=std::filesystem;
constexpr double fps=165,lead=.083,sourceRate=24;
constexpr double lengthSeconds=165.28;
float sourceFrame(double seconds){
 return clamp(float((seconds-lead)*sourceRate),0.f,3963.999f);
}
struct Soundtrack{
 vector<char> samples;HWAVEOUT stream{};WAVEHDR data{};double start=0;
 Soundtrack(){
 ifstream pcm(L"sound.pcm",ios::binary|ios::ate);
 if(pcm&&pcm.tellg()==streampos(29155328)){
 samples.resize(29155328);pcm.seekg(0);if(!pcm.read(samples.data(),samples.size()))samples.clear();}}
 void halt(){
 if(!stream)return;
 waveOutReset(stream);if(data.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(stream,&data,sizeof(data));
 waveOutClose(stream);stream=nullptr;data={};
 }
 void begin(double t,bool muted){
 halt();if(muted||samples.empty())return;
 size_t p=size_t(max(0.,t)*44100.)*4;
 if(p>=samples.size())return;
 WAVEFORMATEX fmt={WAVE_FORMAT_PCM,2,44100,176400,4,16,0};
 if(waveOutOpen(&stream,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){stream=nullptr;return;}
 data.lpData=samples.data()+p;data.dwBufferLength=DWORD(samples.size()-p);start=double(p)/176400;
 if(waveOutPrepareHeader(stream,&data,sizeof(data))||waveOutWrite(stream,&data,sizeof(data)))halt();}
 double clockTime(){
 if(!stream)return -1;
 MMTIME m{};m.wType=TIME_SAMPLES;
 if(waveOutGetPosition(stream,&m,sizeof(m)))return -1;
 if(m.wType==TIME_SAMPLES)return start+m.u.sample/44100.;
 if(m.wType==TIME_BYTES)return start+m.u.cb/176400.;
 if(m.wType==TIME_MS)return start+m.u.ms/1000.;
 return -1;}
 ~Soundtrack(){halt();}
};
struct SwapDisplay{
 ComPtr<IDXGISwapChain2> chain;ComPtr<ID3D11Texture2D> back;
 ComPtr<ID3D11RenderTargetView> target;
 HANDLE ready{};
 SwapDisplay(Renderer&g,HWND win){
 DXGI_SWAP_CHAIN_DESC1 conf{};
 conf.Width=g.width;conf.Height=g.height;
 conf.Format=DXGI_FORMAT_R8G8B8A8_UNORM;conf.SampleDesc.Count=1;
 conf.BufferCount=3;conf.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;conf.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
 conf.Flags=DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
 ComPtr<IDXGISwapChain1> first;
 check(g.factory->CreateSwapChainForHwnd(g.d.Get(),win,&conf,nullptr,nullptr,&first),"display");
 g.factory->MakeWindowAssociation(win,DXGI_MWA_NO_ALT_ENTER);
 check(first.As(&chain),"flip");check(chain->SetMaximumFrameLatency(2),"frame pacing");
 ready=chain->GetFrameLatencyWaitableObject();if(!ready)throw runtime_error("latency handle");
 check(chain->GetBuffer(0,IID_PPV_ARGS(&back)),"back buffer");
 check(g.d->CreateRenderTargetView(back.Get(),nullptr,&target),"display target");
 }
 ~SwapDisplay(){if(ready)CloseHandle(ready);}
};
struct Budget{
 using Q=ComPtr<ID3D11Query>;
 struct Timer{Q freq,a,b;bool busy=false;int tick=-1;};
 vector<float> direct;
 array<Timer,12> sample;unsigned index=0;
 Renderer&g;float lastMS=0;float average=4.6f;int quiet=0;
 Budget(Renderer&gpu):g(gpu){
 for(auto&t:sample){
 D3D11_QUERY_DESC q{D3D11_QUERY_TIMESTAMP_DISJOINT};
 check(g.d->CreateQuery(&q,&t.freq),"rate query");q.Query=D3D11_QUERY_TIMESTAMP;
 check(g.d->CreateQuery(&q,&t.a),"start query");check(g.d->CreateQuery(&q,&t.b),"end query");}}
 float update(double ms){
 lastMS=float(ms);average=mix(average,(float)min(30.,ms),ms>average?.47f:.13f);
 if(average>5.12f){
 quiet=0;float old=g.renderScale;
 g.renderScale=max(.5f,g.renderScale*(average>7.f?.82f:.925f));
 if(g.renderScale<old)average=4.61f;}
 else if(average<3.94f&&++quiet>9){g.renderScale=min(1.f,g.renderScale+.035f);quiet=0;}
 return g.renderScale;}
 bool collect(Timer&t){
 if(!t.busy)return true;
 auto&ctx=g.ctx;
 D3D11_QUERY_DATA_TIMESTAMP_DISJOINT hz{};UINT64 a=0,b=0;
 const UINT flags=D3D11_ASYNC_GETDATA_DONOTFLUSH;
 if(ctx->GetData(t.freq.Get(),&hz,sizeof(hz),flags)!=S_OK)return false;
 if(!hz.Disjoint&&hz.Frequency){
 if(ctx->GetData(t.a.Get(),&a,sizeof(a),flags)!=S_OK||
 ctx->GetData(t.b.Get(),&b,sizeof(b),flags)!=S_OK)return false;
 if(b>=a){
 update((b-a)*1000./hz.Frequency);
 if(t.tick>=0&&size_t(t.tick)<direct.size())direct[t.tick]=lastMS;
 }}
 t.busy=false;
 return true;}
 bool begin(int tick=-1){
 auto&ctx=g.ctx;auto&t=sample[index];
 if(!collect(t))return false;
 t.tick=tick;ctx->Begin(t.freq.Get());ctx->End(t.a.Get());return true;}
 void end(){auto&t=sample[index];g.ctx->End(t.b.Get());g.ctx->End(t.freq.Get());t.busy=true;index=(index+1)%sample.size();}
};
struct Controls{
 bool done=false,paused=false,drag=false,changed=true,autoSize=true,muted=false,resetAudio=false;
 int mode=0,study=0,x=0,y=0;
 float orbit=0,tilt=0,zoom=1,relight=0;
 double seconds=0;
 void seek(double to){seconds=clamp(to,0.,lengthSeconds-.004);changed=true;resetAudio=true;}
 void toggle(){paused=!paused;resetAudio=true;changed=true;}
 void reset(){orbit=0;tilt=0;zoom=1;relight=0;mode=0;study=0;changed=true;}
 void key(unsigned k,bool repeat){
 if(k==VK_ESCAPE)done=true;
 if(!repeat){
 if(k==VK_SPACE)toggle();
 if(k=='R')reset();
 if(k=='M'){muted=!muted;resetAudio=true;}
 if(k=='V')mode=(mode+1)%4;
 if(k>=VK_F1&&k<=VK_F4)mode=int(k-VK_F1);
 if(k==VK_F5)autoSize=!autoSize;
 if(k==VK_F6)mode=4;
 if(k==VK_F7)mode=5;
 if(k==VK_TAB){study=(study+1)%5;if(!paused)toggle();orbit=0;tilt=0;zoom=1;}
 if(k==VK_HOME)seek(0);
 if(k>='1'&&k<='9'){
 int cuts[]={242,867,1475,1915,2175,2336,2952,3121,3409};study=0;seek(lead+cuts[k-'1']/sourceRate);}}
 if(k==VK_LEFT||k==VK_RIGHT)seek(seconds+(k==VK_LEFT?-1:1)*(paused?1./sourceRate:5.));
 if(k=='A')orbit-=5;if(k=='D')orbit+=5;
 if(k=='W')zoom*=.928f;if(k=='S')zoom*=1.078f;
 if(k=='Q')relight-=10;if(k=='E')relight+=10;
 zoom=clamp(zoom,.21f,4.f);changed=true;}
 void draw(Scene&sc,Renderer&g,ID3D11RenderTargetView*target=nullptr){
 float f=sourceFrame(seconds);
 sc.evaluate(f,study,orbit,relight);
 auto&cam=sc.cam;
 if(tilt!=0||zoom!=1){
 V r=cam.right(),off=cam.eye-cam.target;
 float t=tilt*rad;
 cam.eye=cam.target+(off*cosf(t)+cross(r,off)*sinf(t)+r*(dot(r,off)*(1-cosf(t))))*zoom;
 sc.fx.sortPuffs(cam);}
 g.render(sc.b,cam,sc.light,f,mode,target);changed=false;}
};
Controls controls;
LRESULT CALLBACK procedure(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
 auto&c=controls;int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
 switch(msg){
 case WM_CLOSE:case WM_DESTROY:c.done=true;return 0;
 case WM_KEYDOWN:c.key((unsigned)w,(l&(1UL<<30))!=0);return 0;
 case WM_LBUTTONDOWN:c.x=x;c.y=y;c.drag=true;SetCapture(hwnd);return 0;
 case WM_LBUTTONUP:c.drag=false;ReleaseCapture();return 0;
 case WM_CAPTURECHANGED:c.drag=false;return 0;
 case WM_MOUSEMOVE:if(c.drag){c.orbit-=(x-c.x)*.193f;c.tilt=clamp(c.tilt+(y-c.y)*.137f,-67.f,67.f);c.x=x;c.y=y;c.changed=true;}return 0;
 case WM_MOUSEWHEEL:c.zoom=clamp(c.zoom*powf(.913f,GET_WHEEL_DELTA_WPARAM(w)/120.f),.21f,4.f);c.changed=true;return 0;
 case WM_KILLFOCUS:if(!c.paused)c.toggle();return 0;
 case WM_SETCURSOR:if(LOWORD(l)==HTCLIENT){SetCursor(nullptr);return TRUE;}break;
 }return DefWindowProc(hwnd,msg,w,l);
}
int displaySelfTest(bool forceNative){
 Scene sc;Soundtrack audio;
 Renderer gpu(640,360,sc.b,1024);Budget budget(gpu);
 vector<U> rgb;ofstream log("check.txt");
 log<<"No window or audio device. PCM bytes "<<audio.samples.size()<<"\n";
 double delta=0;
 for(int i=0;i<78;i++){
 Controls c;int frames[]={278,340,542,719,999,1123,1443,1908,2175,2375,2675,2950,3130,3420,3702};
 c.seconds=lead+frames[i%15]/sourceRate;
 if(i>=15)c.key(VK_F1+(i/15)%4,false);
 if(i>=60){c.key('A',false);c.key('Q',false);c.key('W',false);c.tilt=7;}
 bool query=!forceNative&&budget.begin();
 gpu.renderScale=forceNative?1.f:1-(i%5)*.095f;
 c.draw(sc,gpu);if(query)budget.end();
 gpu.pixels(rgb);
 double luma=0;for(size_t j=0;j<rgb.size();j+=61){auto v=rgb[j];luma+=((v&255)+((v>>8)&255)+((v>>16)&255))*.333333;}
 luma/=rgb.size()/61.;delta+=luma;
 if(i<15&&luma<1)throw runtime_error("empty self check frame "+to_string(i));
 uint64_t digest=14695981039346656037ull;
 for(auto p:rgb)digest=(digest^p)*1099511628211ull;
 log<<i<<" "<<luma<<" "<<gpu.triangles<<" "<<hex<<digest<<dec<<"\n";}
 log<<"Pass, aggregate "<<delta<<"\n";
 return 0;
}
struct PaceClock{
 HANDLE timer=nullptr;
 PaceClock(){
 timer=CreateWaitableTimerExW(nullptr,nullptr,0x2,TIMER_ALL_ACCESS);
 if(!timer)timer=CreateWaitableTimerW(nullptr,FALSE,nullptr);
 if(!timer)throw runtime_error("pacing timer");}
 void until(Clock::time_point time){
 auto left=chrono::duration_cast<chrono::nanoseconds>(time-Clock::now()).count();
 if(left>120000){
 LARGE_INTEGER due;due.QuadPart=-(left-86000)/100;
 if(!SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE))throw runtime_error("arm timer");
 WaitForSingleObject(timer,200);}
 while(Clock::now()<time)YieldProcessor();}
 ~PaceClock(){if(timer)CloseHandle(timer);}
};
int pace(bool native,bool shortRun,bool slices){
 Scene sc;Renderer g(2560,1440,sc.b,2048);
 ComPtr<IDXGIDevice> scheduler;if(SUCCEEDED(g.d.As(&scheduler)))scheduler->SetGPUThreadPriority(-3);
 Budget budget(g);PaceClock timer;
 constexpr int slots=12;
 ComPtr<ID3D11Query> fence[slots];
 D3D11_QUERY_DESC q{D3D11_QUERY_EVENT};
 for(auto&x:fence)check(g.d->CreateQuery(&q,&x),"fence");
 Controls c;
 auto complete=[&](int tick){
 if(tick<0)return true;
 BOOL done=FALSE;auto hr=g.ctx->GetData(fence[tick%slots].Get(),&done,sizeof(done),D3D11_ASYNC_GETDATA_DONOTFLUSH);
 check(hr,"fence");return hr==S_OK&&done;};
 for(int f:{280,520,885,1425,1904,2175,2955,3136,3417}){
 c.seconds=f/sourceRate+lead;c.draw(sc,g);}
 g.ctx->End(fence[0].Get());g.ctx->Flush();while(!complete(0))SwitchToThread();
 string dest=native?"pace-native":"pace-auto";if(shortRun)dest+="-sample";if(slices)dest+="-cuts";
 ofstream csv(dest+".csv"),log(dest+".txt");
 if(!csv||!log)throw runtime_error("benchmark log");
 csv<<"tick,source_frame,scale,cpu_submit_ms,start_lateness_ms,prev_inflight,two_back_inflight,three_back_inflight,gpu_ms\n";
 int count=slices?3300:shortRun?1320:27253,late[3]{},full=0,over=0;float minimum=1;double area=0,worst=0;
 struct Tick{float frame,scale;double cost,drift;bool a,b,d;};
 vector<Tick> ticks(count);budget.direct.assign(count,-1);
 auto origin=Clock::now();
 for(int i=0;i<count;i++){
 auto due=origin+chrono::nanoseconds(I(i)*1000000000/165);
 timer.until(due);auto entered=Clock::now();
 bool a=!complete(i-1),b=!complete(i-2),d=!complete(i-3);
 late[0]+=a;late[1]+=b;late[2]+=d;
 if(slices){
 constexpr int sequences[]={1671,2210,3177,3379};
 c.seconds=lead+sequences[i/825]/24.+double(i%825)/fps;}
 else c.seconds=lead+(shortRun?I(i)*3964/count/sourceRate:i/fps);
 bool got=budget.begin(i);
 if(native)g.renderScale=1;
 c.draw(sc,g);if(got)budget.end();
 g.ctx->End(fence[i%slots].Get());g.ctx->Flush();
 double cost=chrono::duration<double,milli>(Clock::now()-entered).count();
 double drift=chrono::duration<double,milli>(entered-due).count();worst=max(worst,drift);
 if(cost>1000./165.)over++;
 if(g.renderScale>.9999f)full++;
 minimum=min(minimum,g.renderScale);area+=g.renderScale*g.renderScale;
 ticks[i]={sourceFrame(c.seconds),g.renderScale,cost,drift,a,b,d};
 if(i%1650==0){log<<"tick "<<i<<" pending after 2 ticks "<<late[1]<<endl;csv.flush();}}
 while(!complete(count-1))SwitchToThread();
 log<<"headless wall_s "<<chrono::duration<double>(Clock::now()-origin).count()<<" total "<<count<<" full_resolution "<<full<<" min_scale "<<minimum<<" mean_internal_area "<<area/count<<endl;
 log<<"still pending after one/two/three ticks "<<late[0]<<" "<<late[1]<<" "<<late[2]<<", CPU submit >6.061 ms "<<over<<", max wake lateness ms "<<worst<<endl;
 for(auto&t:budget.sample)budget.collect(t);
 vector<float> timings,submits;
 for(int i=0;i<count;i++){
 const Tick&t=ticks[i];
 csv<<i<<","<<t.frame<<","<<t.scale<<","<<t.cost<<","<<t.drift<<","<<t.a<<","<<t.b<<","<<t.d<<","<<budget.direct[i]<<"\n";
 if(budget.direct[i]>=0)timings.push_back(budget.direct[i]);
 submits.push_back(float(t.cost));}
 auto stats=[&](const char*name,vector<float> &v){
 if(v.empty())return;
 sort(v.begin(),v.end());
 auto q=[&](double p){return v[clamp(int(ceil(p*v.size()))-1,0,int(v.size()-1))];};
 log<<name<<" n "<<v.size()<<" p50 "<<q(.5)<<" p95 "<<q(.95)<<" p99 "<<q(.99)<<" p99.9 "<<q(.999)<<" max "<<v.back()<<" over_6.061ms "<<(v.end()-upper_bound(v.begin(),v.end(),1000.f/165.f))<<endl;};
 stats("CPU_ms",submits);stats("GPU_ms",timings);
 return 0;}
// Offline cross-check: CPU ray intersection vs. the actual depth buffer, without
// constructing a swap chain or opening an audio stream.
int compareDepth(){
 Scene sc;Renderer gpu(1280,720,sc.b,1024);
 ComPtr<IDXGIDevice> scheduler;
 if(SUCCEEDED(gpu.d.As(&scheduler)))scheduler->SetGPUThreadPriority(-3);
 Image read=gpu.texture(gpu.width,gpu.height,DXGI_FORMAT_R32_TYPELESS,0);
 ofstream out("raycheck.csv"),log("raycheck.txt");
 out<<"frame,pixel_x,pixel_y,shape,instance,triangle,material,cpu_z,gpu_z,abs_error,z_relative_error,world_x,world_y,world_z,normal_x,normal_y,normal_z,u,v\n";
 out<<setprecision(9);
 int count=0,sky=0,consistent=0;vector<float> errors;
 for(int frame:{252,338,426,535,663,736,850,896,965,1058,1129,1173,1273,1345,1416,1477,1617,1811,1930,2011,2136,2175,2313,2375,2486,2616,2765,2800,2835,2842,2950,3032,3115,3252,3367,3414,3451,3491}){
 sc.evaluate(float(frame));gpu.render(sc.b,sc.cam,sc.light,float(frame));
 gpu.ctx->CopyResource(read.tex.Get(),gpu.depth.tex.Get());
 D3D11_MAPPED_SUBRESOURCE mem{};check(gpu.ctx->Map(read.tex.Get(),0,D3D11_MAP_READ,0,&mem),"readback depth");
 for(auto pt:{pair{640,360},pair{573,119},pair{381,401},pair{1010,521},pair{215,229},pair{727,601}}){
 int x=pt.first,y=pt.second;
 auto h=trace(sc.b,sc.cam,(x+.5f)/gpu.width,(y+.5f)/gpu.height);
 float raw=reinterpret_cast<float*>(static_cast<char*>(mem.pData)+mem.RowPitch*y)[x];
 float z=.06f/(1.00006f-raw);
 bool empty=raw>=1;
 bool miss=h.shape<0;
 if(!isfinite(z)||z<=0)throw runtime_error("invalid raster depth");
 count++;
 if(miss&&empty){sky++;consistent++;}
 float e=miss?0:abs(h.z-z),rel=e/max(.0001f,h.z);
 if(!miss&&!empty){errors.push_back(rel);if(rel<.002f)consistent++;}
 out<<frame<<","<<x<<","<<y<<","<<(miss?"sky":sc.b.shapes[h.shape].name)<<","<<h.instance<<","<<h.triangle<<","<<h.material<<","<<(miss?-1:h.z)<<","<<(empty?-1:z)<<","<<e<<","<<rel<<","<<h.point.x<<","<<h.point.y<<","<<h.point.z<<","<<h.normal.x<<","<<h.normal.y<<","<<h.normal.z<<","<<h.u<<","<<h.v<<"\n";
 }
 gpu.ctx->Unmap(read.tex.Get(),0);
 }
 if(!out||errors.empty())return 2;
 sort(errors.begin(),errors.end());
 log<<"1280x720. Tests "<<count<<", two methods agree at 0.2% relative z tolerance "<<consistent<<", both sky "<<sky<<", both hit "<<errors.size()<<".\nMedian relative error on hits "<<errors[errors.size()/2]<<", p95 "<<errors[errors.size()*95/100]<<", maximum "<<errors.back()<<".\n";
 return consistent==count?0:4;
}
int capture(int frame){
 if(frame<0||frame>=F)return 2;
 Scene sc;Renderer gpu(2560,1440,sc.b,2048);
 vector<U> rgb;fs::create_directories("capture");
 sc.evaluate(float(frame));
 for(int view=0;view<6;view++){
 gpu.render(sc.b,sc.cam,sc.light,float(frame),view);
 gpu.pixels(rgb);
 const char* labels[]={"lit","wire","normal","clay","depth","material"};
 bitmap("capture/"+to_string(frame)+"-"+labels[view]+".bmp",rgb.data(),gpu.width,gpu.height);
 }
 return 0;
}
int runPlayer(wstring args){
 wchar_t name[32768];DWORD n=GetModuleFileNameW(nullptr,name,32768);
 if(!n||n==32768)return 3;
 fs::current_path(fs::path(name).parent_path());
 auto flag=[&](const wchar_t*arg){return args.find(arg)!=wstring::npos;};
 if(flag(L"--audit"))return compareDepth();
 if(flag(L"--capture")){
 auto a=args.find(L"--capture")+9;
 int frame=a<args.size()?_wtoi(args.c_str()+a):2175;
 return capture(frame);}
 if(flag(L"--paced"))return pace(flag(L"--native"),flag(L"--short"),flag(L"--cuts"));
 if(flag(L"--check"))return displaySelfTest(flag(L"--native"));
 auto&c=controls;c.muted=flag(L"--silent");c.autoSize=!flag(L"--native");
 bool windowed=flag(L"--window");
 bool traceDisplay=flag(L"--trace-display");
 ofstream timing;
 if(traceDisplay){
 timing.open("presentation.csv");
 timing<<"submission,wall_seconds,reference_frame,render_scale,submitted_id,presented_id,present_refresh,sync_refresh,sync_qpc,hr_stats\n";}
 if(flag(L"--study")){c.paused=true;c.seconds=lead+2175/sourceRate;}
 SetProcessDPIAware();
 int sw=GetSystemMetrics(SM_CXSCREEN),sh=GetSystemMetrics(SM_CYSCREEN);
 int w=windowed?min(1440,sw*3/4):sw,h=windowed?w*9/16:sh;
 if(!windowed&&abs(w*9-h*16)>16){int unit=min(w/16,h/9);w=unit*16;h=unit*9;}
 Scene sc;Renderer gpu(w,h,sc.b,2048);Budget budget(gpu);Soundtrack audio;
 WNDCLASSW wc{};wc.hInstance=GetModuleHandle(nullptr);wc.lpfnWndProc=procedure;wc.lpszClassName=L"FrameLab165.D3D";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
 if(!RegisterClassW(&wc))throw runtime_error("register window");
 DWORD style=windowed?(WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX):WS_POPUP;
 RECT rect{0,0,w,h};AdjustWindowRect(&rect,style,FALSE);
 HWND hwnd=CreateWindowExW(0,wc.lpszClassName,L"FrameLab 165   /   3D Reconstruction",style,
 (sw-w)/2,(sh-h)/2,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,wc.hInstance,nullptr);
 if(!hwnd)throw runtime_error("window");
 {
 SwapDisplay display(gpu,hwnd);
 // Warm the graphics driver before opening an audio device.
 for(int frame:{271,519,1197,1510,2175,2920,3442}){
 sc.evaluate(float(frame));gpu.render(sc.b,sc.cam,sc.light,float(frame));}
 c.draw(sc,gpu,display.target.Get());check(display.chain->Present(0,0),"initial present");
 ShowWindow(hwnd,SW_SHOW);
 auto origin=Clock::now();double base=c.seconds;
 if(!c.paused)audio.begin(c.seconds,c.muted);
 int nframes=0;
 while(!c.done){
 MSG m;while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
 if(m.message==WM_QUIT)c.done=true;TranslateMessage(&m);DispatchMessageW(&m);}
 if(c.done)break;
 if(c.resetAudio){
 audio.begin(c.seconds,c.muted||c.paused);base=c.seconds;origin=Clock::now();c.resetAudio=false;
 }
 if(c.paused&&!c.changed){MsgWaitForMultipleObjects(0,nullptr,FALSE,120,QS_ALLINPUT);continue;}
 if(WaitForSingleObject(display.ready,250)!=WAIT_OBJECT_0)continue;
 if(!c.paused){
 double now=base+chrono::duration<double>(Clock::now()-origin).count();
 if(nframes%15==0){double at=audio.clockTime();if(at>=0&&abs(at-now)<.25)base+=clamp((at-now)*.19,-.003,.003);}
 c.seconds=max(c.seconds,now);
 if(c.seconds>=lengthSeconds)break;
 }
 bool tune=!c.paused&&c.autoSize;
 if(!tune)gpu.renderScale=1;
 bool query=tune&&budget.begin();
 c.draw(sc,gpu,display.target.Get());
 if(query)budget.end();
 auto hr=display.chain->Present(1,0);check(hr,"present");nframes++;
 if(traceDisplay){
 UINT submit=0;DXGI_FRAME_STATISTICS data{};
 display.chain->GetLastPresentCount(&submit);
 auto stat=display.chain->GetFrameStatistics(&data);
 timing<<nframes<<","<<setprecision(12)<<chrono::duration<double>(Clock::now()-origin).count()<<","<<sourceFrame(c.seconds)<<","<<gpu.renderScale<<","<<submit<<","<<data.PresentCount<<","<<data.PresentRefreshCount<<","<<data.SyncRefreshCount<<","<<data.SyncQPCTime.QuadPart<<","<<long(stat)<<"\n";}
 if(hr==DXGI_STATUS_OCCLUDED&&!c.paused)c.toggle();
 }}
 DestroyWindow(hwnd);return 0;
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int)try{return runPlayer(args?args:L"");}
catch(const exception&e){ofstream("player-error.log")<<e.what()<<endl;return 1;}
