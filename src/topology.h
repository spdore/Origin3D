#pragma once
#include "geometry.h"
#include <cstdint>
#include <fstream>
// The immutable and per-pose vertices are two disjoint heaps on the GPU.
// Indices are relative to a mesh-local base vertex. Runs stop only at
// triangle boundaries. Preserve vertex order and every FP32 component.
struct Topology {
 struct Draw { unsigned start,count; int base; };
 vector<vector<Draw>> runs;
 size_t indexBytes=0,staticBytes=0,poseBytes=0;
 bool narrow=true;
 template<class Upload>void pack(const Batch&b,bool compact,Upload upload){
 narrow=compact;
 auto begin=b.vertices.begin();
 poseBytes=size_t(b.liveEnd-b.liveStart)*sizeof(Vertex);
 runs.resize(b.shapes.size());
 if(!compact){
 staticBytes=b.vertices.size()*sizeof(Vertex);
 indexBytes=b.indices.size()*sizeof(unsigned);
 for(auto&s:b.shapes)runs[&s-b.shapes.data()].push_back({s.first,s.count,s.animated?-b.liveStart:0});
 upload(b.vertices.data(),b.indices.data());return;
 }
 vector<Vertex> fixed;
 fixed.reserve(b.vertices.size()-b.liveEnd+b.liveStart);
 fixed.insert(fixed.end(),begin,begin+b.liveStart);
 fixed.insert(fixed.end(),begin+b.liveEnd,b.vertices.end());
 vector<uint16_t> stream(b.indices.size());
 size_t checked=0;
 for(size_t id=0;id<b.shapes.size();id++){
 const auto&s=b.shapes[id];
 unsigned last=s.first+s.count;
 if(s.count%3||last>b.indices.size())throw runtime_error("invalid triangle span");
 for(unsigned first=s.first;first<last;){
 unsigned lo=UINT32_MAX,hi=0,end=first;
 while(end<last){
 auto&ix=b.indices;
 unsigned a=min(lo,min(ix[end],min(ix[end+1],ix[end+2])));
 unsigned z=max(hi,max(ix[end],max(ix[end+1],ix[end+2])));
 if(z-a>=65535)break;
 lo=a;hi=z;end+=3;}
 if(end==first||hi>=b.vertices.size())throw runtime_error("vertex window overflow");
 unsigned offset=s.animated?unsigned(b.liveStart):lo>=unsigned(b.liveEnd)?unsigned(b.liveEnd-b.liveStart):0;
 bool inside=lo>=unsigned(b.liveStart)&&hi<unsigned(b.liveEnd);
 if(s.animated!=inside||(!s.animated&&lo<unsigned(b.liveEnd)&&hi>=unsigned(b.liveStart)))throw runtime_error("static/dynamic mesh overlap");
 int base=int(lo-offset);
 runs[id].push_back({first,end-first,base});
 for(unsigned k=first;k<end;k++){
 stream[k]=uint16_t(b.indices[k]-lo);
 unsigned addr=unsigned(base)+stream[k];
 if(addr+offset!=b.indices[k])throw runtime_error("index changed");
 if((s.animated?addr>=unsigned(b.liveEnd-b.liveStart):addr>=fixed.size()))throw runtime_error("outside vertex buffer");
 }
 checked+=end-first;
 first=end;
 }}
 if(checked!=b.indices.size())throw runtime_error("missing triangle range");
 staticBytes=fixed.size()*sizeof(Vertex);indexBytes=stream.size()*sizeof(uint16_t);
 upload(fixed.data(),stream.data());}
 void save(const Batch&b,const string&name)const{
 ofstream csv(name);
 csv<<"shape,mesh,animated,first_index,indices,base_vertex,bytes\n";
 for(size_t i=0;i<runs.size();i++)for(auto&r:runs[i])csv<<i<<",\""<<b.shapes[i].name<<"\","<<b.shapes[i].animated<<","<<r.start<<","<<r.count<<","<<r.base<<","<<r.count*(narrow?2:4)<<"\n";
 if(!csv)throw runtime_error("index report");}
};
