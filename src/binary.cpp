#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3d11shader.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <filesystem>
#include <algorithm>
#include <cstring>
#include <sstream>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <bitset>
#include <vector>
#include <stdexcept>
#include "shaders.h"
#pragma comment(lib, "d3dcompiler")
#pragma comment(lib, "dxguid")
using namespace std;
using Microsoft::WRL::ComPtr;
namespace fs=std::filesystem;

void save(fs::path p,const void *ptr,size_t n) {
 ofstream f(p,ios::binary);
 if(!f.write(static_cast<const char*>(ptr),n))throw runtime_error("writing "+p.string());
}
void bits(fs::path p,const unsigned char* buffer,size_t n) {
 ofstream f(p);f<<hex<<setfill('0');
 string table[256];
 for(int k=0;k<256;k++)table[k]=bitset<8>(k).to_string();
 for(size_t i=0;i<n;i++){
 if(i%8==0)f<<setw(8)<<i<<"  ";
 f<<table[buffer[i]]<<(i%8==7?'\n':' ');
 }
 if(!f)throw runtime_error("writing "+p.string());
}
void cpuText(fs::path exe){
 ifstream f(exe,ios::binary|ios::ate);
 if(!f)throw runtime_error("opening own player executable");
 vector<unsigned char> bytes(static_cast<size_t>(f.tellg()));
 f.seekg(0);if(!f.read(reinterpret_cast<char*>(bytes.data()),bytes.size()))throw runtime_error("PE read");
 auto at=[&](size_t pos,size_t length)->const unsigned char*{
 if(pos>bytes.size()||length>bytes.size()-pos)throw runtime_error("PE section bounds");
 return bytes.data()+pos;};
 auto h=reinterpret_cast<const IMAGE_DOS_HEADER*>(at(0,sizeof(IMAGE_DOS_HEADER)));
 if(h->e_magic!=IMAGE_DOS_SIGNATURE)throw runtime_error("MZ header");
 auto n=reinterpret_cast<const IMAGE_NT_HEADERS64*>(at(h->e_lfanew,sizeof(IMAGE_NT_HEADERS64)));
 if(n->Signature!=IMAGE_NT_SIGNATURE||n->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64)throw runtime_error("requires x64 build");
 size_t first=h->e_lfanew+offsetof(IMAGE_NT_HEADERS64,OptionalHeader)+n->FileHeader.SizeOfOptionalHeader;
 ofstream csv("reports/sections.csv");
 csv<<"name,rva,virtual_bytes,file_offset,file_bytes,entry_rva\n";
 for(int j=0;j<n->FileHeader.NumberOfSections;j++){
 auto s=reinterpret_cast<const IMAGE_SECTION_HEADER*>(at(first+j*sizeof(IMAGE_SECTION_HEADER),sizeof(IMAGE_SECTION_HEADER)));
 string name(reinterpret_cast<const char*>(s->Name),strnlen_s(reinterpret_cast<const char*>(s->Name),8));
 csv<<name<<","<<s->VirtualAddress<<","<<s->Misc.VirtualSize<<","<<s->PointerToRawData<<","<<s->SizeOfRawData<<","<<n->OptionalHeader.AddressOfEntryPoint<<"\n";
 if(name==".text"){
 size_t useful=min(s->Misc.VirtualSize,s->SizeOfRawData);
 auto raw=at(s->PointerToRawData,useful);
 save("reports/shaders/player-x64.text.bin",raw,useful);
 bits("reports/shaders/player-x64.text.bits",raw,useful);
 cout<<"x64 executable instructions, .text "<<useful<<" bytes\n";
 }}
}
int main(int argc,char**argv)try {
 fs::create_directories("reports/shaders");
 if(argc>1){cpuText(argv[1]);return 0;}
 ofstream source("reports/shaders/scene.hlsl",ios::binary);
 source.write(program,strlen(program));if(!source)throw runtime_error("saving HLSL");
 ofstream header("work/embedded.h"),csv("reports/shaders/stats.csv");
 csv<<"entry,profile,byte_count,dxbc_instructions,temp_registers,float_ops,int_ops,uint_ops,static_flow,dynamic_flow,texture_loads,texture_samples,resource_bindings\n";
 header<<"#pragma once\n#include <cstring>\nnamespace embedded {\nstruct Shader{const void* data;size_t size; const void* GetBufferPointer()const{return data;} size_t GetBufferSize()const{return size;}};\n";
 string lookup;
 for(const char*entry:{"mainVS","mainPS","lightVS","smokeVS","smokePS","screenVS","skyPS","brightPS","ambientPS","diffusionPS","aperturePS","finalPS","scalesPS","probePS"}){
 string name=entry,profile=name.substr(name.size()-2)=="VS"?"vs_5_0":"ps_5_0";
 ComPtr<ID3DBlob> code,err,listing;
 HRESULT hr=D3DCompile(program,strlen(program),"scene.hlsl",nullptr,nullptr,entry,profile.c_str(),D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_ENABLE_STRICTNESS,0,&code,&err);
 if(FAILED(hr)){if(err)cerr<<static_cast<char*>(err->GetBufferPointer())<<endl;throw runtime_error("compile "+name);}
 auto raw=static_cast<const unsigned char*>(code->GetBufferPointer());
 auto len=code->GetBufferSize();
 if(memcmp(raw,"DXBC",4)!=0)throw runtime_error("unexpected shader encoding");
 if(FAILED(D3DDisassemble(raw,len,D3D_DISASM_ENABLE_INSTRUCTION_NUMBERING,nullptr,&listing)))throw runtime_error("disassembly");
 ComPtr<ID3D11ShaderReflection> reflection;
 if(FAILED(D3DReflect(raw,len,IID_PPV_ARGS(&reflection))))throw runtime_error("reflection");
 D3D11_SHADER_DESC d={};if(FAILED(reflection->GetDesc(&d)))throw runtime_error("shader descriptor");
 fs::path path="reports/shaders/"+name;
 save(path.string()+".dxbc",raw,len);
 save(path.string()+".asm",listing->GetBufferPointer(),listing->GetBufferSize()-1);
 bits(path.string()+".bits",raw,len);
 csv<<name<<","<<profile<<","<<len<<","<<d.InstructionCount<<","<<d.TempRegisterCount<<","<<d.FloatInstructionCount<<","<<d.IntInstructionCount<<","<<d.UintInstructionCount<<","<<d.StaticFlowControlCount<<","<<d.DynamicFlowControlCount<<","<<d.TextureLoadInstructions<<","<<d.TextureNormalInstructions+d.TextureCompInstructions+d.TextureBiasInstructions+d.TextureGradientInstructions<<","<<d.BoundResources<<"\n";
 header<<"alignas(16) static constexpr unsigned char "<<name<<"_code[]={\n";
 for(size_t i=0;i<len;i++){header<<int(raw[i])<<",";if((i&31)==31)header<<"\n";}
 header<<"};\n";
 lookup+=" if(std::strcmp(name,\""+name+"\")==0){static constexpr Shader code{"+name+"_code,sizeof("+name+"_code)};return &code;}\n";
 cout<<left<<setw(12)<<name<<right<<setw(6)<<len<<" bytes, "<<d.InstructionCount<<" DXBC instructions\n";
 }
 header<<"inline const Shader* get(const char*name){\n"<<lookup<<"return nullptr;}\n}\n";
 if(!header||!csv)throw runtime_error("writing build products");
 return 0;
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
