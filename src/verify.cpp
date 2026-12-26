#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>
#include <vector>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <string>
#include "image.h"
#pragma comment(lib,"mfplat")
#pragma comment(lib,"mfreadwrite")
#pragma comment(lib,"mfuuid")
#pragma comment(lib,"ole32")
using namespace std;
using Microsoft::WRL::ComPtr;
void ck(HRESULT hr){if(FAILED(hr)){cerr<<"HRESULT 0x"<<hex<<hr<<endl;throw runtime_error("stream verification");}}
void examine(const wchar_t*path,bool video,int expected,int sample){
 ComPtr<IMFSourceReader> r;ck(MFCreateSourceReaderFromURL(path,nullptr,&r));
 DWORD id=video?MF_SOURCE_READER_FIRST_VIDEO_STREAM:MF_SOURCE_READER_FIRST_AUDIO_STREAM;
 ck(r->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS,FALSE));ck(r->SetStreamSelection(id,TRUE));
 ComPtr<IMFMediaType> mt;ck(MFCreateMediaType(&mt));ck(mt->SetGUID(MF_MT_MAJOR_TYPE,video?MFMediaType_Video:MFMediaType_Audio));
 ck(mt->SetGUID(MF_MT_SUBTYPE,video?MFVideoFormat_NV12:MFAudioFormat_PCM));
 ck(r->SetCurrentMediaType(id,nullptr,mt.Get()));mt.Reset();ck(r->GetCurrentMediaType(id,&mt));
 unsigned w=0,h=0,n=0,d=0;
 if(video){ck(MFGetAttributeSize(mt.Get(),MF_MT_FRAME_SIZE,&w,&h));ck(MFGetAttributeRatio(mt.Get(),MF_MT_FRAME_RATE,&n,&d));cout<<"video "<<w<<"x"<<h<<" "<<n<<"/"<<d<<" fps ";}
 else{ck(mt->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,&n));cout<<"audio "<<n<<"Hz ";}
 I prev=-99999999,first=0,end=0,bytes=0;int frames=0;double level=0;
 for(;;){
 DWORD flags=0;I ts=0;ComPtr<IMFSample> sm;
 ck(r->ReadSample(id,0,nullptr,&flags,&ts,&sm));
 if(flags&MF_SOURCE_READERF_ERROR)throw runtime_error("decode");
 if(!sm){if(flags&MF_SOURCE_READERF_ENDOFSTREAM)break;continue;}
 if(ts<prev)throw runtime_error("backward PTS");
 if(!frames)first=ts;prev=ts;I duration=0;ck(sm->GetSampleDuration(&duration));end=ts+duration;
 DWORD size=0;ck(sm->GetTotalLength(&size));bytes+=size;
 if(!video||frames==sample){
 ComPtr<IMFMediaBuffer> buf;ck(sm->ConvertToContiguousBuffer(&buf));
 if(video){
 vector<BYTE> data;ComPtr<IMF2DBuffer> twod;
 if(SUCCEEDED(buf.As(&twod))){ck(twod->GetContiguousLength(&size));data.resize(size);ck(twod->ContiguousCopyTo(data.data(),size));}
 else{BYTE*p=nullptr;ck(buf->Lock(&p,nullptr,&size));data.assign(p,p+size);ck(buf->Unlock());}
 const auto strideH=unsigned(data.size()*2/(3*w));
 if(data.size()!=w*h*3/2)cerr<<" NV12 bytes "<<data.size()<<" coded height "<<strideH<<" expected visible "<<h<<endl;
 if(data.size()!=w*strideH*3/2||strideH<h||strideH>((h+31)&~31u))throw runtime_error("size mismatch");
 vector<U>image(768*432);
 for(int y=0;y<432;y++)for(int x=0;x<768;x++){
 int u=x*w/768,v=y*h/432,uv=w*strideH+(v/2)*w+(u&~1);
 int l=(data[v*w+u]-16)*298,a=data[uv]-128,b=data[uv+1]-128;
 auto cv=[](int i){return unsigned(clamp((i+128)>>8,0,255));};
 image[y*768+x]=cv(l+459*b)|(cv(l-55*a-136*b)<<8)|(cv(l+541*a)<<16)|0xff000000U;}
 bitmap("work/readback.bmp",image.data(),768,432);}
 else{BYTE*p=nullptr;ck(buf->Lock(&p,nullptr,&size));for(DWORD j=0;j<size/2;j+=13)level+=abs(int(reinterpret_cast<short*>(p)[j]));ck(buf->Unlock());}}
 frames++;}
 cout<<"samples "<<frames<<" pts_start "<<first<<" pts_end "<<end<<" decoded_bytes "<<bytes;
 if(!video)cout<<" audio_sum "<<level;
 cout<<endl;
 if(video&&expected&&frames!=expected)throw runtime_error("frame count");
 if(!frames)throw runtime_error("no samples");}
int wmain(int argc,wchar_t**argv)try{
 if(argc<2)return 1;
 ck(CoInitializeEx(nullptr,COINIT_MULTITHREADED));ck(MFStartup(MF_VERSION));
 examine(argv[1],true,argc>2?_wtoi(argv[2]):0,argc>3?_wtoi(argv[3]):0);
 examine(argv[1],false,0,0);MFShutdown();CoUninitialize();return 0;
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
