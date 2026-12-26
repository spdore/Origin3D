#pragma once
#include "exposure.h"
namespace gauge{
// This sensor model only sees newly rendered geometry, never the reference.
// Re-integrate five shutter samples in approximate display-linear RGB, retain
// the full resolution output, then predict the degraded Y, Cb and Cr samples.
inline constexpr char cs[]=R"HLSL(
Texture2D<float4> im : register(t0);
Texture2D<float4> a : register(t1);
Texture2D<float4> b : register(t2);
Texture2D<float4> c : register(t3);
Texture2D<float4> d : register(t4);
RWTexture2D<float4> radiance : register(u0);
RWTexture2D<unorm float4> output : register(u1);
cbuffer Params:register(b0){float2 size;float2 sigma;};
[numthreads(16,8,1)]void integrate(uint3 id:SV_DispatchThreadID){
 if(any(id.xy>=size))return;
 float3 m=im.Load(id).rgb;
 float3 e=a.Load(id).rgb,f=b.Load(id).rgb,g=c.Load(id).rgb,h=d.Load(id).rgb;
 float3 sum=.24*m*m+.16*(e*e+h*h)+.22*(f*f+g*g);
 radiance[id.xy]=float4(sum,1);}
[numthreads(16,8,1)]void horizontal(uint3 id:SV_DispatchThreadID){
 if(id.x>=1104||id.y>=size.y)return;
 float x=(id.x+.5)*size.x/1104-.5;
 float3 sum=0;float total=0;
 int offset=(int)round(x),radius=(int)ceil(3.12*sigma.x);
 [loop]for(int i=-radius;i<=radius;++i){
 float dist=(offset+i-x)/sigma.x;
 float value=exp2(-.72134752*dist*dist);
 float3 v=im.Load(int3(clamp(offset+i,0,int(size.x)-1),id.y,0)).rgb;
 total+=value;sum+=v*value;}
 radiance[id.xy]=float4(sum/total,1);}
float3 row(int2 id){
 float y=(id.y+.5)*size.y/622-.5;
 int offset=(int)round(y),radius=(int)ceil(3.12*sigma.y);
 float3 sum=0;float total=0;
 [loop]for(int i=-radius;i<=radius;++i){
 float dist=(offset+i-y)/sigma.y;
 float value=exp2(-.72134752*dist*dist);
 float3 v=im.Load(int3(id.x,clamp(offset+i,0,int(size.y)-1),0)).rgb;
 sum+=value*v;total+=value;}
 return sqrt(max(0,sum/total));}
float4 encode(float3 k,float2 uv){
 float y=dot(k,float3(65.481,128.553,24.966))+16;
 return float4(round(float3(y,uv))/255.,1);}
[numthreads(16,8,1)]void subsample(uint3 id:SV_DispatchThreadID){
 // Nominal-range BT.601 is a hypothesis: the supplied clip does not
 // declare its matrix. The 2x2 average is taken after the transfer curve.
 int2 p=id.xy*2;
 if(p.x>=1104||p.y>=622)return;
 float3 c0=row(p),c1=row(p+int2(1,0)),c2=row(p+int2(0,1)),c3=row(p+int2(1,1));
 float3 col=.25*(c0+c1+c2+c3);
 float2 uv=128+float2(dot(col,float3(-37.797,-74.203,112)),dot(col,float3(112,-93.786,-18.214)));
 output[p]=encode(c0,uv);output[p+int2(1,0)]=encode(c1,uv);
 output[p+int2(0,1)]=encode(c2,uv);output[p+int2(1,1)]=encode(c3,uv);}
[numthreads(16,8,1)]void finish(uint3 id:SV_DispatchThreadID){
 if(any(id.xy>=size))return;
 output[id.xy]=float4(sqrt(max(0,im.Load(id).rgb)),1);}
)HLSL";
struct Observer{
 Renderer&g;
 using Shader=ComPtr<ID3D11ComputeShader>;
 struct Target{
 ComPtr<ID3D11Texture2D> tex;
 ComPtr<ID3D11ShaderResourceView> srv;
 ComPtr<ID3D11UnorderedAccessView> uav;
 };
 Shader photon,blurX,reduce,resolve;
 Target full,halfway,downsized,master;
 Image r,copy,sub[4];
 ComPtr<ID3D11Buffer> settings;
 Shader shader(const char*name){
 ComPtr<ID3DBlob> code,err;
 HRESULT hr=D3DCompile(cs,sizeof(cs)-1,"observe.hlsl",nullptr,nullptr,name,"cs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&err);
 if(FAILED(hr)&&err)cerr<<(char*)err->GetBufferPointer();
 check(hr,name);Shader s;check(g.d->CreateComputeShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&s),name);return s;}
 void init(Target&t,int w,int h,bool ldr=false){
 D3D11_TEXTURE2D_DESC desc{};desc.Width=w;desc.Height=h;desc.MipLevels=1;desc.ArraySize=1;desc.Format=ldr?DXGI_FORMAT_R8G8B8A8_UNORM:DXGI_FORMAT_R16G16B16A16_FLOAT;desc.SampleDesc.Count=1;
 desc.BindFlags=D3D11_BIND_UNORDERED_ACCESS|D3D11_BIND_SHADER_RESOURCE;
 check(g.d->CreateTexture2D(&desc,nullptr,&t.tex),"observer texture");
 check(g.d->CreateShaderResourceView(t.tex.Get(),nullptr,&t.srv),"observer SRV");
 check(g.d->CreateUnorderedAccessView(t.tex.Get(),nullptr,&t.uav),"observer UAV");}
 Observer(Renderer&g):g(g){
 photon=shader("integrate");blurX=shader("horizontal");reduce=shader("subsample");resolve=shader("finish");
 init(full,g.width,g.height);init(halfway,W,g.height);init(downsized,W,H,true);
 r=g.texture(W,H,DXGI_FORMAT_R8G8B8A8_UNORM,0);
 for(auto&f:sub)f=g.texture(g.width,g.height,DXGI_FORMAT_R8G8B8A8_UNORM,1);
 settings=g.buffer(16,D3D11_BIND_CONSTANT_BUFFER,nullptr);}
 void dispatch(Shader s,int w,int h,ID3D11ShaderResourceView**input,Target&t,int count=1,int slot=0){
 auto&ctx=g.ctx;ctx->CSSetShader(s.Get(),nullptr,0);ctx->CSSetShaderResources(0,count,input);
 ctx->CSSetUnorderedAccessViews(slot,1,t.uav.GetAddressOf(),nullptr);
 ctx->Dispatch((w+15)/16,(h+7)/8,1);
 ID3D11ShaderResourceView* clear[5]={};ID3D11UnorderedAccessView*none=nullptr;
 ctx->CSSetShaderResources(0,count,clear);ctx->CSSetUnorderedAccessViews(slot,1,&none,nullptr);}
 void read(Target&t,Image&i,vector<U>&pixels){
 g.ctx->CopyResource(i.tex.Get(),t.tex.Get());D3D11_MAPPED_SUBRESOURCE m{};
 check(g.ctx->Map(i.tex.Get(),0,D3D11_MAP_READ,0,&m),"observer read");
 pixels.resize(i.width*i.height);
 for(int y=0;y<i.height;y++)memcpy(pixels.data()+y*i.width,(Byte*)m.pData+y*m.RowPitch,i.width*4);
 g.ctx->Unmap(i.tex.Get(),0);}
 void develop(Scene&sc,int frame,vector<U>&pixels,bool keep=false,string prefix="work/master-"){
 float f=float(frame);
 exposure::sample(sc,g,sub,f,24);
 sc.evaluate(f);g.render(sc.b,sc.cam,sc.light,f);
 int w=g.width,h=g.height;
 float sigma=exposure::model(f).spread;
 // Account for the nonzero reconstruction footprint of the master.
 auto residual=[&](float scale){
 return sqrtf(max(.22f,sigma*sigma*scale*scale-.163f));};
 float value[4]={float(w),float(h),residual(float(w)/W),residual(float(h)/H)};
 memcpy(g.mapWrite(settings.Get()),value,16);g.ctx->Unmap(settings.Get(),0);
 g.ctx->CSSetConstantBuffers(0,1,settings.GetAddressOf());
 ID3D11ShaderResourceView* inputs[]={g.color.srv.Get(),sub[0].srv.Get(),sub[1].srv.Get(),sub[2].srv.Get(),sub[3].srv.Get()};
 dispatch(photon,w,h,inputs,full,5);
 dispatch(blurX,W,h,full.srv.GetAddressOf(),halfway);
 dispatch(reduce,W/2,H/2,halfway.srv.GetAddressOf(),downsized,1,1);
 read(downsized,r,pixels);
 if(keep){
 if(!master.tex){init(master,w,h,true);copy=g.texture(w,h,DXGI_FORMAT_R8G8B8A8_UNORM,0);}
 dispatch(resolve,w,h,full.srv.GetAddressOf(),master,1,1);
 vector<U>img;read(master,copy,img);bitmap(prefix+to_string(frame)+".bmp",img.data(),w,h);}}
};
}
