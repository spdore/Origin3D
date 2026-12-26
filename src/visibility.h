#pragma once
#include "geometry.h"
// Conservative support tests of each transformed object against both projection volumes.
struct Visibility{
 struct Range{unsigned start=0,count=0;};
 struct Box{V center,half;};
 vector<Box> boxes;vector<Range> primary,light;
 vector<Instance> packed;
 Visibility(const Batch&b){
 for(auto&shape:b.shapes){
 V lo=white*1e9f,hi=-lo;
 for(unsigned k=0;k<shape.count;k++){
 V p=b.vertices[b.indices[shape.first+k]].p;
 lo={min(lo.x,p.x),min(lo.y,p.y),min(lo.z,p.z)};
 hi={max(hi.x,p.x),max(hi.y,p.y),max(hi.z,p.z)};}
 boxes.push_back({(hi+lo)*.5f,(hi-lo)*.5f});}
 primary.resize(boxes.size());light.resize(boxes.size());
 packed.reserve(24576);
 }
 int build(const Batch&b,const Camera&cam,const LightState&l,V xx,V yy,int mode){
 float s=1/tanf(.5f*cam.fov*rad);V x=cam.right()*(s*.5625f),y=cam.up()*s,d=cam.forward();
 V planes[]={d,d*(1+cam.shiftX*2)+x,d*(1-cam.shiftX*2)-x,d*(1-cam.shiftY*2)+y,d*(1+cam.shiftY*2)-y};
 packed.clear();
 int draws=0;
 for(size_t k=0;k<boxes.size();k++){
 const auto&a=boxes[k];const auto&list=b.items[k];
 auto&camList=primary[k];auto&sunList=light[k];
 unsigned first=(unsigned)packed.size();
 camList={first,0};sunList={first,0};
 if(list.empty())continue;
 if(b.shapes[k].animated){packed.insert(packed.end(),list.begin(),list.end());sunList.count=camList.count=unsigned(list.size());draws+=int(list.size());continue;}
 if(int(k)==b.plume){packed.insert(packed.end(),list.begin(),list.end());camList.count=unsigned(list.size());draws+=int(list.size());continue;}
 // Main-only, shared, and shadow-only spans use one contiguous upload.
 size_t split=first;
 for(auto&o:list){
 V c=o.o.a+o.x.a*a.center.x+o.y.a*a.center.y+o.z.a*a.center.z;
 V A=o.x.a*a.half.x,B=o.y.a*a.half.y,C=o.z.a*a.half.z;
 auto support=[&](V n){return abs(dot(A,n))+abs(dot(B,n))+abs(dot(C,n));};
 V delta=c-cam.eye;bool camera=true;
 for(V n:planes){if(dot(delta,n)<-support(n)){camera=false;break;}}
 V q=c-l.focus;
 bool casts=(mode==0||mode==3)&&!l.card&&o.o.w!=Line&&o.o.w!=Flash&&o.o.w!=Light
 &&abs(dot(q,xx))<=l.shadowRadius+support(xx)
 &&abs(dot(q,yy))<=l.shadowRadius+support(yy);
 if(!camera&&!casts)continue;
 packed.push_back(o);
 if(camera){
 size_t pos=first+camList.count++;
 if(pos+1!=packed.size())swap(packed[pos],packed.back());
 if(!casts){if(split!=pos)swap(packed[split],packed[pos]);split++;}
 }
 draws++;}
 sunList.start=(unsigned)split;sunList.count=(unsigned)(packed.size()-split);
 }
 return draws;
 }
};
