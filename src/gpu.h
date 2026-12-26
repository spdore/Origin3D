#pragma once
#include "geometry.h"
#include "image.h"
#ifdef EMBED_SHADERS
#include "../work/embedded.h"
#else
#include "shaders.h"
#endif
#include "visibility.h"
#include "topology.h"
#include "grading.h"
#include "irradiance.h"
#include "radiance.h"
#include "field.h"
#include "drink.h"
#include "optical_profile.h"
#include "signs.h"
#include <wrl/client.h>
#include <d3d11.h>
#include <dxgi1_5.h>
#include <d3dcompiler.h>
#include <chrono>
#include <cstring>
#include <sstream>
#pragma comment(lib,"dxgi")
#pragma comment(lib,"d3d11")
#pragma comment(lib,"d3dcompiler")
using Microsoft::WRL::ComPtr;
using Clock=std::chrono::steady_clock;
void check(HRESULT hr,const char* reason){
 if(FAILED(hr)){ostringstream m;m<<reason<<" 0x"<<hex<<(unsigned)hr;throw runtime_error(m.str());}
}
struct Image{
 ComPtr<ID3D11Texture2D> tex;
 ComPtr<ID3D11RenderTargetView> rtv;
 ComPtr<ID3D11ShaderResourceView> srv;
 ComPtr<ID3D11DepthStencilView> dsv;
 int width=0,height=0;
};
struct Renderer{
 ComPtr<ID3D11ShaderResourceView> patchView;
 ComPtr<ID3D11Texture2D> patchData;
 bool forceDisabled=false;
 float lightSweep=0.f;int overrideCharts=-1;
 void upload(int shot,int category,const unsigned*ptr){
 for(int part=0;part<2;part++){
 int which=field::planes*shot+2*category+part;
 ctx->UpdateSubresource(patchData.Get(),which,nullptr,ptr+part*field::count,field::dim*4,0);}}
 void beginCharts(){
 D3D11_TEXTURE2D_DESC t{};
 t.Width=t.Height=field::dim;t.MipLevels=1;t.ArraySize=field::depth;
 t.Format=DXGI_FORMAT_R8G8B8A8_UNORM;t.SampleDesc.Count=1;t.BindFlags=D3D11_BIND_SHADER_RESOURCE;
 array<unsigned,field::count> initial{};initial.fill(field::zero);
 vector<D3D11_SUBRESOURCE_DATA> data(field::depth);
 for(auto&d:data){d.pSysMem=initial.data();d.SysMemPitch=field::dim*4;}
 for(auto&a:field::charts)if(a.material){
 int plane=a.shot*field::planes+a.material*2;
 if(a.shot<0||a.material<1||a.material>=field::slots||plane+1>=field::depth)throw runtime_error("invalid illumination chart");
 for(int i=0;i<2;i++)data[plane+i].pSysMem=a.stops.data()+i*field::count;}
 check(d->CreateTexture2D(&t,data.data(),&patchData),"surface radiometry");
 check(d->CreateShaderResourceView(patchData.Get(),nullptr,&patchView),"patches");}

 ComPtr<IDXGIFactory2> factory;ComPtr<IDXGIAdapter1> adapter;
 ComPtr<ID3D11Device> d;ComPtr<ID3D11DeviceContext> ctx;
 ComPtr<ID3D11VertexShader> mainVS,lightVS,screenVS,smokeVS;
 ComPtr<ID3D11PixelShader> mainPS,skyPS,brightPS,finalPS,diffusionPS,aperturePS,smokePS,ambientPS,scalesPS,probePS;
 ComPtr<ID3D11BlendState> over;
 ComPtr<ID3D11InputLayout> layout;ComPtr<ID3D11Buffer> vb,ib,inst,cb,live;
 ComPtr<ID3D11RasterizerState> solid,wire,bias;
 ComPtr<ID3D11SamplerState> wrapS,compareS,clampS;
 ComPtr<ID3D11DepthStencilState> depthTest,noDepth;
 Image color,depth,shadow,scene,glow,diffusion,blurred,ambient,smoke,readback,grain,signs,scales,probe,beverage;
 const SurfaceTable* manual=nullptr;
 const radiance::Field* environment=nullptr;
 float renderScale=1.f;bool ungraded=false,occlusion=true,prepass=true;
 int width,height,capacity=0,triangles=0,calls=0,instances=0;
 struct Constants{Row eye,rightV,upV,dir,sun,lightX,lightY,focus,settings,lightPt,anim,mode,res,grade[7],optics,flare,profile[components],optical[components],gains[64],blockers[24];radiance::Field lobes;Row response;};
 Visibility lists;Topology topology;
 Renderer(int w,int h,const Batch&b,int sm=2048,bool compact=true):width(w),height(h),lists(b){
 check(CreateDXGIFactory1(IID_PPV_ARGS(&factory)),"factory");
 SIZE_T best=0;
 for(unsigned i=0;;i++){
 ComPtr<IDXGIAdapter1> a; if(factory->EnumAdapters1(i,&a)!=S_OK)break;
 DXGI_ADAPTER_DESC1 desc{};a->GetDesc1(&desc);
 if(!(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) && (!adapter||desc.DedicatedVideoMemory>best)){
 adapter=a;best=desc.DedicatedVideoMemory;}
 }
 D3D_FEATURE_LEVEL fl=D3D_FEATURE_LEVEL_11_0;
 check(D3D11CreateDevice(adapter.Get(),adapter?D3D_DRIVER_TYPE_UNKNOWN:D3D_DRIVER_TYPE_HARDWARE,nullptr,
 D3D11_CREATE_DEVICE_SINGLETHREADED,&fl,1,D3D11_SDK_VERSION,&d,nullptr,&ctx),"hardware device");
 DXGI_ADAPTER_DESC1 desc{};if(adapter)adapter->GetDesc1(&desc);
 char name[256]{};WideCharToMultiByte(CP_UTF8,0,desc.Description,-1,name,256,nullptr,nullptr);
 cout<<name<<" / "<<(best>>20)<<" MiB / "<<w<<"x"<<h<<" / shadow "<<sm<<endl;
#ifdef EMBED_SHADERS
 auto compile=[](const char* entry,const char*){
 auto shader=embedded::get(entry);
 if(!shader)throw runtime_error(entry);
 return shader;};
#else
 auto compile=[&](const char* entry,const char*profile){
 ComPtr<ID3DBlob> code,msg;
 HRESULT rc=D3DCompile(program,strlen(program),"scene.hlsl",nullptr,nullptr,entry,profile,D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_ENABLE_STRICTNESS,0,&code,&msg);
 if(FAILED(rc)&&msg)cerr<<static_cast<char*>(msg->GetBufferPointer());
 check(rc,entry);return code;};
#endif
 auto vs=[&](const char* entry,ComPtr<ID3D11VertexShader>&dst){
 auto code=compile(entry,"vs_5_0");check(d->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&dst),entry);return code;};
 auto ps=[&](const char* entry,ComPtr<ID3D11PixelShader>&dst){
 auto code=compile(entry,"ps_5_0");check(d->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&dst),entry);};
 auto code=vs("mainVS",mainVS);vs("lightVS",lightVS);vs("screenVS",screenVS);vs("smokeVS",smokeVS);ps("smokePS",smokePS);ps("ambientPS",ambientPS);
 ps("mainPS",mainPS);ps("skyPS",skyPS);ps("brightPS",brightPS);ps("diffusionPS",diffusionPS);ps("aperturePS",aperturePS);ps("scalesPS",scalesPS);ps("probePS",probePS);ps("finalPS",finalPS);
 D3D11_INPUT_ELEMENT_DESC e[8]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
 {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
 {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0}};
 for(unsigned j=0;j<5;j++)e[j+3]={"TEXCOORD",j+1,DXGI_FORMAT_R32G32B32A32_FLOAT,1,16*j,D3D11_INPUT_PER_INSTANCE_DATA,1};
 check(d->CreateInputLayout(e,8,code->GetBufferPointer(),code->GetBufferSize(),&layout),"layout");
 topology.pack(b,compact,[&](const Vertex* vertices,const void* indices){
 vb=buffer(topology.staticBytes,D3D11_BIND_VERTEX_BUFFER,vertices);
 ib=buffer(topology.indexBytes,D3D11_BIND_INDEX_BUFFER,indices);});
 if(b.liveEnd>b.liveStart)live=buffer((b.liveEnd-b.liveStart)*sizeof(Vertex),D3D11_BIND_VERTEX_BUFFER,nullptr);

 cb=buffer(sizeof(Constants),D3D11_BIND_CONSTANT_BUFFER,nullptr);
 D3D11_RASTERIZER_DESC raster{};raster.FillMode=D3D11_FILL_SOLID;raster.CullMode=D3D11_CULL_NONE;raster.DepthClipEnable=TRUE;
 check(d->CreateRasterizerState(&raster,&solid),"solid");
 raster.FillMode=D3D11_FILL_WIREFRAME;check(d->CreateRasterizerState(&raster,&wire),"wire");
 raster.FillMode=D3D11_FILL_SOLID;raster.SlopeScaledDepthBias=1.6f;raster.DepthBias=32;raster.DepthBiasClamp=.001f;
 check(d->CreateRasterizerState(&raster,&bias),"bias");
 D3D11_BLEND_DESC blend{};auto&state=blend.RenderTarget[0];state.BlendEnable=TRUE;state.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
 state.SrcBlend=state.SrcBlendAlpha=D3D11_BLEND_ONE;state.DestBlend=state.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;state.BlendOp=state.BlendOpAlpha=D3D11_BLEND_OP_ADD;
 check(d->CreateBlendState(&blend,&over),"smoke blend");
 D3D11_DEPTH_STENCIL_DESC test{};test.DepthEnable=TRUE;test.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;test.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
 check(d->CreateDepthStencilState(&test,&depthTest),"test");test.DepthEnable=FALSE;
 check(d->CreateDepthStencilState(&test,&noDepth),"noDepth");
 D3D11_SAMPLER_DESC samp{};samp.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;samp.MaxLOD=D3D11_FLOAT32_MAX;samp.ComparisonFunc=D3D11_COMPARISON_ALWAYS;
 samp.AddressU=samp.AddressV=samp.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;
 check(d->CreateSamplerState(&samp,&wrapS),"wrap");
 samp.AddressU=samp.AddressV=samp.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
 check(d->CreateSamplerState(&samp,&clampS),"clamp");
 samp.AddressU=samp.AddressV=samp.AddressW=D3D11_TEXTURE_ADDRESS_BORDER;
 for(float&v:samp.BorderColor)v=1;samp.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;samp.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;
 check(d->CreateSamplerState(&samp,&compareS),"comparison");
 color=texture(w,h,DXGI_FORMAT_R8G8B8A8_UNORM,1);
 depth=texture(w,h,DXGI_FORMAT_R32_TYPELESS,2);shadow=texture(sm,sm,DXGI_FORMAT_R32_TYPELESS,2);
 scene=texture(w,h,DXGI_FORMAT_R11G11B10_FLOAT,1);glow=texture(max(1,w/4),max(1,h/4),DXGI_FORMAT_R11G11B10_FLOAT,1);
 diffusion=texture(glow.width,glow.height,DXGI_FORMAT_R11G11B10_FLOAT,1);
 blurred=texture((w+1)/2,(h+1)/2,DXGI_FORMAT_R11G11B10_FLOAT,1);
 ambient=texture((w+1)/2,(h+1)/2,DXGI_FORMAT_R8_UNORM,1);
 smoke=texture((w+3)/4,(h+3)/4,DXGI_FORMAT_R16G16B16A16_FLOAT,1);
 beginCharts();
 auto signBytes=makeSigns();signs=texture(512,8192,DXGI_FORMAT_R8_UNORM,3);
 ctx->UpdateSubresource(signs.tex.Get(),0,nullptr,signBytes.data(),512,0);ctx->GenerateMips(signs.srv.Get());
 BeverageArt art;
 beverage=texture(art.width,art.height,DXGI_FORMAT_R8_UNORM,3);
 ctx->UpdateSubresource(beverage.tex.Get(),0,nullptr,art.data.data(),art.width,0);ctx->GenerateMips(beverage.srv.Get());
 grain=texture(256,256,DXGI_FORMAT_R8G8B8A8_UNORM,3);
 vector<unsigned> data(256*256);
 for(int y=0;y<256;y++)for(int x=0;x<256;x++){
 float f=0,amp=.49f,z=0;
 for(int size=8;size<=256;size*=2){
 float u=x*size/256.f,v=y*size/256.f;int ix=int(u),iy=int(v);
 auto h=[&](int a,int b){return noise(((ix+a)%size)+size*((iy+b)%size)+size*size);};
 f+=amp*mix(mix(h(0,0),h(1,0),smooth(u-ix)),mix(h(0,1),h(1,1),smooth(u-ix)),smooth(v-iy));z+=amp;amp*=.6f;
 }
 unsigned k=x+y*256;
 data[k]=unsigned(f/z*255)|(unsigned(noise(k)*255)<<8)|(unsigned(noise(k+65536)*255)<<16)|(unsigned(noise(k+131072)*255)<<24);
 }
 ctx->UpdateSubresource(grain.tex.Get(),0,nullptr,data.data(),1024,0);ctx->GenerateMips(grain.srv.Get());
 // Procedural material is generated exactly once on the GPU.
 scales=texture(1024,1024,DXGI_FORMAT_R8G8B8A8_UNORM,3);
 viewport(scales);ctx->OMSetRenderTargets(1,scales.rtv.GetAddressOf(),nullptr);
 ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 ctx->VSSetShader(screenVS.Get(),nullptr,0);ctx->PSSetShader(scalesPS.Get(),nullptr,0);
 ctx->RSSetState(solid.Get());ctx->PSSetShaderResources(1,1,grain.srv.GetAddressOf());
 ctx->PSSetSamplers(0,1,wrapS.GetAddressOf());ctx->Draw(3,0);
 ctx->OMSetRenderTargets(0,nullptr,nullptr);ctx->GenerateMips(scales.srv.Get());buildProbe();
 }
 void buildProbe(){
 D3D11_TEXTURE2D_DESC tex{};
 tex.Width=tex.Height=256;tex.ArraySize=6;tex.Format=DXGI_FORMAT_R16G16B16A16_FLOAT;
 tex.SampleDesc.Count=1;tex.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
 tex.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS|D3D11_RESOURCE_MISC_TEXTURECUBE;
 check(d->CreateTexture2D(&tex,nullptr,&probe.tex),"probe cube");
 probe.width=probe.height=256;
 D3D11_SHADER_RESOURCE_VIEW_DESC read{};read.ViewDimension=D3D11_SRV_DIMENSION_TEXTURECUBE;
 read.TextureCube.MipLevels=UINT(-1);read.Format=tex.Format;
 check(d->CreateShaderResourceView(probe.tex.Get(),&read,&probe.srv),"cube SRV");
 ctx->PSSetShader(probePS.Get(),nullptr,0);viewport(probe);
 ctx->PSSetConstantBuffers(0,1,cb.GetAddressOf());
 for(int face=0;face<6;face++){
 D3D11_RENDER_TARGET_VIEW_DESC view{};view.ViewDimension=D3D11_RTV_DIMENSION_TEXTURE2DARRAY;
 view.Format=tex.Format;view.Texture2DArray.FirstArraySlice=face;view.Texture2DArray.ArraySize=1;
 ComPtr<ID3D11RenderTargetView> target;
 check(d->CreateRenderTargetView(probe.tex.Get(),&view,&target),"cube face");
 Constants constants{};constants.eye.w=float(face);
 memcpy(mapWrite(cb.Get()),&constants,sizeof(constants));ctx->Unmap(cb.Get(),0);
 ctx->OMSetRenderTargets(1,target.GetAddressOf(),nullptr);ctx->Draw(3,0);
 }
 ctx->OMSetRenderTargets(0,nullptr,nullptr);ctx->GenerateMips(probe.srv.Get());
 }

 ComPtr<ID3D11Buffer> buffer(size_t size,unsigned bind,const void*init){
 D3D11_BUFFER_DESC desc{};desc.ByteWidth=unsigned(size);desc.BindFlags=bind;
 desc.Usage=init?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DYNAMIC;desc.CPUAccessFlags=init?0:D3D11_CPU_ACCESS_WRITE;
 D3D11_SUBRESOURCE_DATA sub{init};ComPtr<ID3D11Buffer> out;
 check(d->CreateBuffer(&desc,init?&sub:nullptr,&out),"buffer");return out;
 }
 Image texture(int w,int h,DXGI_FORMAT fmt,int kind){
 Image i;i.width=w;i.height=h;
 D3D11_TEXTURE2D_DESC desc{};desc.Width=w;desc.Height=h;desc.MipLevels=kind==3?0:1;desc.ArraySize=1;desc.Format=fmt;desc.SampleDesc.Count=1;
 desc.BindFlags=D3D11_BIND_SHADER_RESOURCE|(kind==2?D3D11_BIND_DEPTH_STENCIL:D3D11_BIND_RENDER_TARGET);
 if(kind==3)desc.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
 if(!kind){desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;}
 check(d->CreateTexture2D(&desc,nullptr,&i.tex),"texture");
 if(!kind)return i;
 if(kind==2){
 D3D11_DEPTH_STENCIL_VIEW_DESC ds{};ds.Format=DXGI_FORMAT_D32_FLOAT;ds.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
 check(d->CreateDepthStencilView(i.tex.Get(),&ds,&i.dsv),"DSV");
 D3D11_SHADER_RESOURCE_VIEW_DESC view{};view.Format=DXGI_FORMAT_R32_FLOAT;view.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;view.Texture2D.MipLevels=1;
 check(d->CreateShaderResourceView(i.tex.Get(),&view,&i.srv),"depth shader resource");
 }else{
 check(d->CreateRenderTargetView(i.tex.Get(),nullptr,&i.rtv),"RTV");
 check(d->CreateShaderResourceView(i.tex.Get(),nullptr,&i.srv),"SRV");
 }return i;
 }
 void* mapWrite(ID3D11Buffer* b){
 D3D11_MAPPED_SUBRESOURCE m{};check(ctx->Map(b,0,D3D11_MAP_WRITE_DISCARD,0,&m),"upload");return m.pData;}
 void viewport(const Image&i,float fraction=1){D3D11_VIEWPORT view{0,0,roundf(i.width*fraction),roundf(i.height*fraction),0,1};ctx->RSSetViewports(1,&view);}
 void render(const Batch&b,const Camera&cam,const LightState&l,float frame,int mode=0,ID3D11RenderTargetView*present=nullptr){
 calls=triangles=instances=0;
 float black[4]={};auto target=present?present:color.rtv.Get();
 if(l.fade<=0){ctx->ClearRenderTargetView(target,black);return;}
 float scale=1/tanf(cam.fov*.5f*rad);
 V sun=unit(l.sun),xx=unit(cross(sun,abs(sun.y)>.98f?Z:Y)),yy=unit(cross(sun,xx));
 bool deformed=false;
 for(size_t i=0;i<b.shapes.size();i++)if(b.shapes[i].animated&&!b.items[i].empty()){deformed=true;break;}
 if(deformed){memcpy(mapWrite(live.Get()),b.vertices.data()+b.liveStart,sizeof(Vertex)*(b.liveEnd-b.liveStart));ctx->Unmap(live.Get(),0);}
 instances=lists.build(b,cam,l,xx,yy,mode);
 if(instances>capacity||!inst){capacity=max(4096,instances+1536);inst=buffer(capacity*sizeof(Instance),D3D11_BIND_VERTEX_BUFFER,nullptr);}
 if(instances){memcpy(mapWrite(inst.Get()),lists.packed.data(),instances*sizeof(Instance));ctx->Unmap(inst.Get(),0);}
 Constants k{{cam.eye,0},{cam.right(),scale*.5625f},{cam.up(),scale},{cam.forward(),0},{sun,0},{xx,0},{yy,0},{l.focus,1/l.shadowRadius},
 {{cam.shiftX*2,-cam.shiftY*2,l.fog},l.exposure},{l.lamp,l.energy},{{frame,l.cloud,float(l.card)},l.fade},{{mode==0&&!b.items[b.plume].empty()?1.f:0.f,float(mode),float(width)},float(height)},{{roundf(width*renderScale)/width,roundf(height*renderScale)/height,1.f/width},1.f/height}};
 adjust(ungraded||!l.calibrated?-5.f:frame,k.grade);
 const auto& response=manual?*manual:lightingTable(ungraded||!l.calibrated?-1.f:frame);
 for(int id=0;id<64;id++)k.gains[id].a=response[id];
 if(l.card==4)emission(frame,k.profile,k.optical);
 bool ao=occlusion&&mode==0&&!l.card&&renderScale>=.73f;
 k.grade[0].w=ao?1.f:0.f;
 const bool blurSeparate=ao&&l.aperture>0.f&&height>=768;
 k.optics={{l.distance,ao?l.aperture:0.f,blurSeparate?1.f:0.f},float(l.blockCount)};
 if(l.blockCount)memcpy(k.blockers,l.blockers,sizeof(Row)*l.blockCount);
 int shot=shotNumber(frame);
 bool charts=overrideCharts>=0?(overrideCharts>0):field::has(shot);
 k.response={{float(field::planes*shot),!forceDisabled&&!ungraded&&l.calibrated&&charts?1.f:0.f,float(field::dim)},lightSweep};
 k.lobes=environment?*environment:radiance::sample(ungraded||!l.calibrated?-1.f:frame);
 if(l.lensGlare>0&&mode==0){V xy=cam.project(l.spark);k.flare={xy,l.lensGlare*s(.01f,7.f,xy.z)*s(1.19f,.87f,max(abs(xy.x-.5f),abs(xy.y-.5f)))};}
 memcpy(mapWrite(cb.Get()),&k,sizeof(k));ctx->Unmap(cb.Get(),0);
 ctx->VSSetConstantBuffers(0,1,cb.GetAddressOf());ctx->PSSetConstantBuffers(0,1,cb.GetAddressOf());
 ID3D11SamplerState* samplers[]={wrapS.Get(),compareS.Get(),clampS.Get()};ctx->PSSetSamplers(0,3,samplers);
 ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);ctx->IASetInputLayout(layout.Get());
 ID3D11Buffer* bufs[]={vb.Get(),inst.Get()};unsigned stride[]={sizeof(Vertex),sizeof(Instance)},start[]={0,0};
 ctx->IASetVertexBuffers(0,2,bufs,stride,start);ctx->IASetIndexBuffer(ib.Get(),topology.narrow?DXGI_FORMAT_R16_UINT:DXGI_FORMAT_R32_UINT,0);
 bool animated=false;
 auto draw=[&](const vector<Visibility::Range>&ranges){for(size_t j=0;j<ranges.size();j++)if(int(j)!=b.plume&&ranges[j].count){
 auto&shape=b.shapes[j];unsigned num=ranges[j].count;
 if(animated!=shape.animated){animated=shape.animated;ctx->IASetVertexBuffers(0,1,animated?live.GetAddressOf():vb.GetAddressOf(),stride,start);}
 for(auto&r:topology.runs[j]){
 ctx->DrawIndexedInstanced(r.count,num,r.start,r.base,ranges[j].start);calls++;triangles+=r.count*num/3;}}};
 ctx->OMSetDepthStencilState(depthTest.Get(),0);
 if((mode==0||mode==3)&&!l.card){
 viewport(shadow);ctx->OMSetRenderTargets(0,nullptr,shadow.dsv.Get());ctx->ClearDepthStencilView(shadow.dsv.Get(),D3D11_CLEAR_DEPTH,1,0);
 ctx->RSSetState(bias.Get());ctx->VSSetShader(lightVS.Get(),nullptr,0);ctx->PSSetShader(nullptr,nullptr,0);draw(lists.light);
 }
 viewport(scene,renderScale);ctx->OMSetRenderTargets(1,scene.rtv.GetAddressOf(),depth.dsv.Get());ctx->ClearDepthStencilView(depth.dsv.Get(),D3D11_CLEAR_DEPTH,1,0);
 ctx->RSSetState(mode==1?wire.Get():solid.Get());ctx->VSSetShader(mainVS.Get(),nullptr,0);
 if(prepass&&mode==0&&((frame>=1350&&frame<1507)||(frame>=1745&&frame<1817)||(frame>=2282&&frame<2500)||(frame>=3249&&frame<3502))){
 ctx->OMSetRenderTargets(0,nullptr,depth.dsv.Get());
 ctx->PSSetShader(nullptr,nullptr,0);draw(lists.primary);
 ctx->OMSetRenderTargets(1,scene.rtv.GetAddressOf(),depth.dsv.Get());}
 ctx->PSSetShader(mainPS.Get(),nullptr,0);
 ID3D11ShaderResourceView* geom[]={grain.srv.Get(),shadow.srv.Get()};ctx->PSSetShaderResources(1,2,geom);ctx->PSSetShaderResources(8,1,signs.srv.GetAddressOf());ctx->PSSetShaderResources(9,1,scales.srv.GetAddressOf());ctx->PSSetShaderResources(10,1,probe.srv.GetAddressOf());ctx->PSSetShaderResources(11,1,beverage.srv.GetAddressOf());ctx->PSSetShaderResources(13,1,patchView.GetAddressOf());draw(lists.primary);
 ctx->IASetInputLayout(nullptr);ctx->RSSetState(solid.Get());ctx->VSSetShader(screenVS.Get(),nullptr,0);
 ctx->PSSetShader(skyPS.Get(),nullptr,0);ctx->Draw(3,0);
 ctx->OMSetDepthStencilState(noDepth.Get(),0);
 if(ao){
 ctx->OMSetRenderTargets(1,ambient.rtv.GetAddressOf(),nullptr);viewport(ambient);
 ctx->PSSetShaderResources(5,1,depth.srv.GetAddressOf());
 ctx->PSSetShader(ambientPS.Get(),nullptr,0);ctx->Draw(3,0);}
 if(mode==0&&!b.items[b.plume].empty()){
 ctx->OMSetRenderTargets(1,smoke.rtv.GetAddressOf(),nullptr);ctx->ClearRenderTargetView(smoke.rtv.Get(),black);viewport(smoke);
 ctx->PSSetShaderResources(5,1,depth.srv.GetAddressOf());ctx->IASetInputLayout(layout.Get());
 ctx->VSSetShader(smokeVS.Get(),nullptr,0);ctx->PSSetShader(smokePS.Get(),nullptr,0);
 ctx->OMSetBlendState(over.Get(),nullptr,0xffffffff);
 if(animated)ctx->IASetVertexBuffers(0,1,vb.GetAddressOf(),stride,start);
 auto& shape=b.shapes[b.plume];
 ctx->DrawIndexedInstanced(shape.count,UINT(b.items[b.plume].size()),shape.first,topology.runs[b.plume][0].base,lists.primary[b.plume].start);calls++;triangles+=2*unsigned(b.items[b.plume].size());
 ctx->OMSetBlendState(nullptr,nullptr,0xffffffff);ctx->IASetInputLayout(nullptr);ctx->VSSetShader(screenVS.Get(),nullptr,0);}
 ctx->OMSetRenderTargets(1,glow.rtv.GetAddressOf(),nullptr);
 ctx->PSSetShaderResources(7,1,ambient.srv.GetAddressOf());ctx->PSSetShaderResources(3,1,scene.srv.GetAddressOf());ctx->PSSetShaderResources(6,1,smoke.srv.GetAddressOf());viewport(glow);
 if(mode==0&&l.card!=4){
 ctx->PSSetShader(brightPS.Get(),nullptr,0);ctx->Draw(3,0);
 ctx->OMSetRenderTargets(1,diffusion.rtv.GetAddressOf(),nullptr);ctx->PSSetShaderResources(4,1,glow.srv.GetAddressOf());
 ctx->PSSetShader(diffusionPS.Get(),nullptr,0);ctx->Draw(3,0);}
 if(blurSeparate){
 ctx->OMSetRenderTargets(1,blurred.rtv.GetAddressOf(),nullptr);viewport(blurred);
 ctx->PSSetShader(aperturePS.Get(),nullptr,0);ctx->Draw(3,0);}
 ctx->OMSetRenderTargets(1,&target,nullptr);ctx->PSSetShaderResources(4,1,diffusion.srv.GetAddressOf());
 if(blurSeparate)ctx->PSSetShaderResources(12,1,blurred.srv.GetAddressOf());
 viewport(color);ctx->PSSetShader(finalPS.Get(),nullptr,0);ctx->Draw(3,0);
 ID3D11ShaderResourceView* clear[14]{};ctx->PSSetShaderResources(0,14,clear);ctx->OMSetRenderTargets(0,nullptr,nullptr);
 }
 void pixels(vector<U>& data){
 if(!readback.tex)readback=texture(width,height,DXGI_FORMAT_R8G8B8A8_UNORM,0);
 ctx->CopyResource(readback.tex.Get(),color.tex.Get());
 D3D11_MAPPED_SUBRESOURCE m{};check(ctx->Map(readback.tex.Get(),0,D3D11_MAP_READ,0,&m),"readback");
 data.resize(width*height);for(int i=0;i<height;i++)memcpy(data.data()+width*i,(char*)m.pData+m.RowPitch*i,width*4);
 ctx->Unmap(readback.tex.Get(),0);
 }
};
