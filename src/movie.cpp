#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <thread>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <codecapi.h>
#include <chrono>
#include <cstring>
#include <sstream>
#pragma comment(lib, "mfplat")
#pragma comment(lib, "mfreadwrite")
#pragma comment(lib, "mfuuid")
#pragma comment(lib, "ole32")
#include "scene.h"
#include "gpu.h"
#include "exposure.h"
int videoW=2560,videoH=1440,videoRate=24,mbps=26;
using namespace std;
using Microsoft::WRL::ComPtr;
using MT = ComPtr<IMFMediaType>;
void ck(HRESULT hr, int line)
{
    if (FAILED(hr))
    {
        ostringstream s;
        s << "line " << line << " HRESULT 0x" << hex << hr;
        throw runtime_error(s.str());
    }
}
#define CK(x) ck((x), __LINE__)
MT type(GUID maj, GUID sub)
{
    MT mt;
    CK(MFCreateMediaType(&mt));
    CK(mt->SetGUID(MF_MT_MAJOR_TYPE, maj));
    CK(mt->SetGUID(MF_MT_SUBTYPE, sub));
    return mt;
}
MT picture(bool enc)
{
    MT mt = type(MFMediaType_Video, enc ? MFVideoFormat_H264 : MFVideoFormat_NV12);
    CK(MFSetAttributeSize(mt.Get(), MF_MT_FRAME_SIZE, videoW, videoH));
    CK(MFSetAttributeRatio(mt.Get(), MF_MT_FRAME_RATE, videoRate, 1));
    CK(MFSetAttributeRatio(mt.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1));
    CK(mt->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive));
    CK(mt->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709));
    CK(mt->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709));
    CK(mt->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709));
    CK(mt->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235));
    if (enc)
    {
        CK(mt->SetUINT32(MF_MT_AVG_BITRATE, mbps * 1000000));
        CK(mt->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High));
    }
    return mt;
}
MT sound(bool enc)
{
    MT mt = type(MFMediaType_Audio, enc ? MFAudioFormat_AAC : MFAudioFormat_PCM);
    CK(mt->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2));
    CK(mt->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, 44100));
    CK(mt->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16));
    CK(mt->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, enc ? 24000 : 176400));
    if (!enc)
        CK(mt->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4));
    return mt;
}
struct Writer
{
    ComPtr<IMFSinkWriter> w;
    DWORD vs = 0, as = 0;
    I audioPos = 0;
    Writer(const wchar_t *name, bool hw)
    {
        ComPtr<IMFAttributes> attr;
        CK(MFCreateAttributes(&attr, 4));
        CK(attr->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, hw));
        CK(attr->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, TRUE));
        CK(MFCreateSinkWriterFromURL(name, nullptr, attr.Get(), &w));
        CK(w->AddStream(picture(true).Get(), &vs));
        CK(w->AddStream(sound(true).Get(), &as));
        CK(w->SetInputMediaType(vs, picture(false).Get(), nullptr));
        CK(w->SetInputMediaType(as, sound(false).Get(), nullptr));
        CK(w->BeginWriting());
    }
    void push(DWORD s, const Byte *data, DWORD size, I pts, I dur)
    {
        ComPtr<IMFSample> sm;
        ComPtr<IMFMediaBuffer> buf;
        CK(MFCreateSample(&sm));
        CK(MFCreateMemoryBuffer(size, &buf));
        BYTE *p;
        CK(buf->Lock(&p, nullptr, nullptr));
        memcpy(p,data,size);
        CK(buf->Unlock());
        CK(buf->SetCurrentLength(size));
        CK(sm->AddBuffer(buf.Get()));
        CK(sm->SetSampleTime(pts));
        CK(sm->SetSampleDuration(dur));
        CK(w->WriteSample(s, sm.Get()));
    }
    void audio(const vector<Byte>&pcm,I end)
    {
        auto time = [](I pos) { return pos * 10000000 / 176400; };
        while (audioPos < I(pcm.size()) && time(audioPos) < end)
        {
            DWORD bytes = DWORD(min<I>(8192, I(pcm.size()) - audioPos));
            I a = time(audioPos), b = time(audioPos + bytes);
            push(as, pcm.data()+audioPos, bytes, a, b - a);
            audioPos += bytes;
        }
    }
};

// A group of 128 threads packs two 4-pixel luma rows and two 2x2 chroma pairs per thread.
const char* packedCode=R"HLSL(
Texture2D<float4> input : register(t0);
RWByteAddressBuffer dst : register(u0);
#ifdef MULTISAMPLE
Texture2D<float4> phase0 : register(t1);
Texture2D<float4> phase1 : register(t2);
Texture2D<float4> phase2 : register(t3);
Texture2D<float4> phase3 : register(t4);
#endif
float3 readColor(int3 p){
 float3 center=input.Load(p).rgb;
#ifdef MULTISAMPLE
 float3 a=phase0.Load(p).rgb;
 float3 b=phase1.Load(p).rgb;
 float3 c=phase2.Load(p).rgb;
 float3 d=phase3.Load(p).rgb;
 return sqrt(.24*center*center+.16*(a*a+d*d)+.22*(b*b+c*c));
#else
 return center;
#endif
}
uint encodeY(int3 c){return 16+((2991*c.r+10064*c.g+1016*c.b+8192)>>14);}
uint encodeUV(int3 c){
 uint u=128+((-1649*c.r-5547*c.g+7196*c.b+32768)>>16);
 uint v=128+((7196*c.r-6536*c.g-660*c.b+32768)>>16);return u|(v<<8);}
[numthreads(16,8,1)]void pack(uint3 t:SV_DispatchThreadID){
 uint w,h;input.GetDimensions(w,h);
 uint x=t.x*4;uint y=t.y*2;
 if(x>=w||y>=h)return;
 uint a=0,b=0,u=0;
 [unroll]for(uint i=0;i<2;i++){
 int3 color=0;
 [unroll]for(uint j=0;j<2;j++){
 uint k=2*i+j;int3 p=int3(x+k,y,0);
 int3 c=(int3)round(readColor(p)*255);
 int3 d=(int3)round(readColor(p+int3(0,1,0))*255);
 a|=encodeY(c)<<(k*8);b|=encodeY(d)<<(k*8);color+=c+d;}
 u|=encodeUV(color)<<(i*16);}
 dst.Store(y*w+x,a);dst.Store((y+1)*w+x,b);dst.Store(w*h+t.y*w+x,u);
})HLSL";
struct Pack{
 Renderer&g;ComPtr<ID3D11Buffer> out,read;
 ComPtr<ID3D11UnorderedAccessView> bytes;ComPtr<ID3D11ComputeShader> cs;
 unsigned size;
 Image sub[4];
 Pack(Renderer&g,bool shutter):g(g),size(g.width*g.height*3/2){
 D3D_SHADER_MACRO defs[]={{"MULTISAMPLE","1"},{nullptr,nullptr}};
 if(shutter)for(auto&f:sub)f=g.texture(g.width,g.height,DXGI_FORMAT_R8G8B8A8_UNORM,1);
 ComPtr<ID3DBlob> code,error;
 auto hr=D3DCompile(packedCode,strlen(packedCode),"nv12.hlsl",shutter?defs:nullptr,nullptr,"pack","cs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&error);
 if(FAILED(hr)&&error)cerr<<(char*)error->GetBufferPointer();
 CK(hr);CK(g.d->CreateComputeShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&cs));
 D3D11_BUFFER_DESC desc{};desc.ByteWidth=size;desc.BindFlags=D3D11_BIND_UNORDERED_ACCESS;
 desc.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS;
 CK(g.d->CreateBuffer(&desc,nullptr,&out));
 D3D11_UNORDERED_ACCESS_VIEW_DESC v{};v.Format=DXGI_FORMAT_R32_TYPELESS;v.ViewDimension=D3D11_UAV_DIMENSION_BUFFER;v.Buffer.Flags=D3D11_BUFFER_UAV_FLAG_RAW;v.Buffer.NumElements=size/4;
 CK(g.d->CreateUnorderedAccessView(out.Get(),&v,&bytes));
 desc.BindFlags=desc.MiscFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
 CK(g.d->CreateBuffer(&desc,nullptr,&read));
 }
 void send(Writer&w,I pts,I duration){
 auto&ctx=g.ctx;ctx->CSSetShader(cs.Get(),nullptr,0);ID3D11ShaderResourceView* views[]={g.color.srv.Get(),sub[0].srv.Get(),sub[1].srv.Get(),sub[2].srv.Get(),sub[3].srv.Get()};
 ctx->CSSetShaderResources(0,5,views);
 ctx->CSSetUnorderedAccessViews(0,1,bytes.GetAddressOf(),nullptr);
 ctx->Dispatch((g.width+63)/64,(g.height+15)/16,1);
 ID3D11ShaderResourceView* clear[5]={};ctx->CSSetShaderResources(0,5,clear);
 ctx->CopyResource(read.Get(),out.Get());D3D11_MAPPED_SUBRESOURCE m{};
 CK(ctx->Map(read.Get(),0,D3D11_MAP_READ,0,&m));
 w.push(w.vs,(Byte*)m.pData,size,pts,duration);ctx->Unmap(read.Get(),0);}
};
int renderMovie(int argc,wchar_t**argv){
 if(argc<2)throw runtime_error("movie.exe file.mp4 [width] [rate] [source_start] [source_end] [throttle] [hardware] [bitrate] [proof] [shutter]");
 auto arg=[&](int n,int fallback){return argc>n?_wtoi(argv[n]):fallback;};
 videoW=arg(2,2560);videoH=videoW*9/16;videoRate=arg(3,24);
 int first=arg(4,0),end=arg(5,3964),limit=arg(6,30);bool hw=arg(7,1)!=0;
 mbps=arg(8,26);bool proof=arg(9,0)>0;
 bool shutter=!proof&&arg(10,videoRate==24)>0;
 if(first<0||first>=end||end>F||videoW%32||videoW<320||videoRate<1||videoRate>240)throw runtime_error("invalid settings");
 vector<Byte> pcm;I firstPts=830000;
 if(!proof){
 ifstream soundFile("bin/sound.pcm",ios::binary|ios::ate);if(!soundFile||soundFile.tellg()!=streampos(29155328))throw runtime_error("bin/sound.pcm");
 I size=I(soundFile.tellg());I start=first?I(44100*(first/24.+.083))*4:0;
 I last=end==3964?size:min(size,I(44100*(end/24.+.083))*4);
 pcm.resize(size_t(last-start));soundFile.seekg(start);if(!soundFile.read((char*)pcm.data(),pcm.size()))throw runtime_error("PCM read");
 if(first)firstPts=0;
 }else{firstPts=0;pcm.resize(20*176400);}
 Scene sc;Renderer g(videoW,videoH,sc.b,2048);
 ComPtr<IDXGIDevice> scheduler;if(SUCCEEDED(g.d.As(&scheduler)))scheduler->SetGPUThreadPriority(-3);
 Pack pack(g,shutter);Writer movie(argv[1],hw);
 auto stamp=[&](int i){return firstPts+I(i)*10000000/videoRate;};
 int n=proof?20*videoRate:((end-first)*videoRate+23)/24;
 auto origin=Clock::now();
 for(int i=0;i<n;i++){
 double t=double(i)/videoRate;
 float f=first+float(24*t);int mode=0;
 if(proof){
 int section=min(int(t/5),3);float p=float(t/5-section);float angle=path(p,{{0,{0}},{.4f,{25}},{.74f,{-36}},{1,{0}}}).x;
 mode=p<.265f?0:p<.44f?1:p<.573f?2:p<.713f?3:0;
 f=section==2?3262:2175;
 float relight=p>.713f?-112*sinf(PI*s(.713f,1,p)):0;
 sc.evaluate(f,section==0?0:section==1?2:section==2?3:1,section>=2?p*360:angle,relight);
 }else{
 if(shutter)exposure::sample(sc,g,pack.sub,f,float(videoRate));
 sc.evaluate(f);}
 g.render(sc.b,sc.cam,sc.light,f,mode);
 movie.audio(pcm,stamp(i));pack.send(movie,stamp(i),stamp(i+1)-stamp(i));
 if(i%120==0)cout<<i<<"/"<<n<<" "<<chrono::duration<double>(Clock::now()-origin).count()<<"s"<<endl;
 if(limit>0)this_thread::sleep_until(origin+chrono::microseconds(I(i+1)*1000000/limit));
 }
 movie.audio(pcm,INT64_MAX);CK(movie.w->Finalize());movie.w.Reset();
 cout<<"finalized frames "<<n<<" audioBytes "<<movie.audioPos<<" elapsed "<<chrono::duration<double>(Clock::now()-origin).count()<<endl;
 return 0;}
int wmain(int argc,wchar_t**argv)try{
 CK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));CK(MFStartup(MF_VERSION));
 int status=renderMovie(argc,argv);MFShutdown();CoUninitialize();return status;
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
