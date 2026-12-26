#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <string>
#include <fstream>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <cmath>
#include <iomanip>
using namespace std;
using Microsoft::WRL::ComPtr;
#pragma comment(lib,"ole32")
#pragma comment(lib,"windowscodecs")
void require(HRESULT r){if(FAILED(r)){cerr<<"0x"<<hex<<r<<endl;throw runtime_error("WIC");}}
using Pixel=uint32_t;
struct Raster{
 ComPtr<IWICImagingFactory> wic;
 Raster(){
 require(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
 require(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic)));
 }
 vector<Pixel> read(const wchar_t*path,int w,int h){
 ComPtr<IWICBitmapDecoder> dec;
 require(wic->CreateDecoderFromFilename(path,nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&dec));
 ComPtr<IWICBitmapFrameDecode> image; require(dec->GetFrame(0,&image));
 UINT width,height;require(image->GetSize(&width,&height));
 wcout<<path<<L"  "<<width<<L"x"<<height<<endl;
 ComPtr<IWICBitmapScaler> sc;require(wic->CreateBitmapScaler(&sc));
 require(sc->Initialize(image.Get(),w,h,WICBitmapInterpolationModeFant));
 ComPtr<IWICFormatConverter> fmt;require(wic->CreateFormatConverter(&fmt));
 require(fmt->Initialize(sc.Get(),GUID_WICPixelFormat32bppBGR,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
 vector<Pixel> p(w*h);
 require(fmt->CopyPixels(nullptr,w*4,UINT(p.size()*4),reinterpret_cast<BYTE*>(p.data())));
 return p;
 }
 void save(const wchar_t* path,vector<Pixel>&img,int w,int h){
 ComPtr<IWICStream> stream;require(wic->CreateStream(&stream));
 require(stream->InitializeFromFilename(path,GENERIC_WRITE));
 ComPtr<IWICBitmapEncoder> encoder;
 require(wic->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder));
 require(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache));
 ComPtr<IWICBitmapFrameEncode> frame;
 require(encoder->CreateNewFrame(&frame,nullptr));require(frame->Initialize(nullptr));
 require(frame->SetSize(w,h));
 auto fmt=GUID_WICPixelFormat24bppBGR;
 require(frame->SetPixelFormat(&fmt));if(fmt!=GUID_WICPixelFormat24bppBGR)throw runtime_error("PNG format");
 vector<BYTE> buf(w*h*3);
 for(size_t i=0;i<img.size();i++)for(unsigned k=0;k<3;k++)buf[3*i+k]=BYTE(img[i]>>(k*8));
 require(frame->WritePixels(h,w*3,UINT(buf.size()),buf.data()));
 require(frame->Commit());require(encoder->Commit());
 }
};
int wmain(int argc,wchar_t**argv)try{
 if(argc<5)throw runtime_error("review.exe sheet.png columns cell_width files...");
 int nx=_wtoi(argv[2]),w=_wtoi(argv[3]),h=w*9/16;
 if(w<64||w>8192||nx<1||nx*w>16400)throw runtime_error("width");
 int ny=(argc-4+nx-1)/nx;
 if(ny*h>16400)throw runtime_error("height");
 Raster io;vector<Pixel>result(nx*ny*w*h),ref;
 for(int i=0;i<argc-4;i++){
 auto img=io.read(argv[4+i],w,h);
 if(i==0)ref=img;
 int64_t sum=0,sq=0,num=0;
 for(int y=0;y<h;y++){
 copy_n(img.data()+y*w,w,result.data()+((i/nx)*h+y)*w*nx+(i%nx)*w);
 if(!i)continue;
 for(int x=0;x<w;x++){
 if(y*622<h*90&&(x*1104<176*w||x*1104>=950*w))continue;
 auto a=img[y*w+x],b=ref[y*w+x];
 for(int shift=0;shift<24;shift+=8){
 int d=int((a>>shift)&255)-int((b>>shift)&255);
 sum+=abs(d);sq+=d*d;num++;}}}
 if(i)wcout<<L"MAE "<<double(sum)/num<<" PSNR "<<10*log10(255.0*255.0*num/max(int64_t(1),sq))<<" n "<<num/3<<endl;
 }
 io.save(argv[1],result,w*nx,h*ny);
 return 0;
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
