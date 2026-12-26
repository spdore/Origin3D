#pragma once
#include "geometry.h"
// Narrow phase. Only transverse crossings through the interior count.
// Tangent contacts, welded seams and degenerate caps are excluded.
namespace meshQA {
inline V lower(V p,V q){return {min(p.x,q.x),min(p.y,q.y),min(p.z,q.z)};}
inline V upper(V p,V q){return {max(p.x,q.x),max(p.y,q.y),max(p.z,q.z)};}
struct Box {
 V lo{1e8f,1e8f,1e8f},hi{-1e8f,-1e8f,-1e8f};
 void expand(V p){lo=lower(lo,p);hi=upper(hi,p);}
 bool hits(const Box&q)const{return lo.x<=q.hi.x&&lo.y<=q.hi.y&&lo.z<=q.hi.z&&hi.x>=q.lo.x&&hi.y>=q.lo.y&&hi.z>=q.lo.z;}
};
struct Face {
 Box box;
 V pt[3],normal;
 int part;
 float u,v;
 bool inside(V p)const{
 for(int i=0;i<3;i++){
 V a=pt[(i+1)%3]-pt[i],d=p-pt[i];
 if(dot(normal,cross(a,d))<=2.e-6f*len(a))return false;}
 return true;}
 bool pierce(const Face&b,V&where)const{
 float z[3]={dot(b.normal,pt[0]-b.pt[0]),dot(b.normal,pt[1]-b.pt[0]),dot(b.normal,pt[2]-b.pt[0])};
 constexpr float e=1.5e-5f;
 for(int i=0;i<3;i++){
 int j=(i+1)%3;
 if(!((z[i]>e&&z[j]<-e)||(z[i]<-e&&z[j]>e)))continue;
 where=mix(pt[i],pt[j],z[i]/(z[i]-z[j]));
 if(b.inside(where))return true;}
 return false;}
 bool crosses(const Face&b,V&where)const{
 if(!box.hits(b.box))return false;
 for(auto&p:pt)for(auto&q:b.pt)if(dot(p-q,p-q)<2.5e-10f)return false;
 return pierce(b,where)||b.pierce(*this,where);}
};
struct Tree {
 struct Node{Box box;int begin,end,left=-1,right=-1;};
 vector<Face> faces;
 vector<Node> nodes;
 void add(Batch&b,int shape,int part,int first=0,int count=-1){
 auto&q=b.shapes[shape];if(!b.items[shape].size())return;
 auto&o=b.items[shape][0];
 T space{o.x.a,o.y.a,o.z.a,o.o.a};
 if(count<0)count=int(q.count)-first;
 for(int k=q.first+first;k<int(q.first)+first+count;k+=3){
 Face face{};face.part=part;
 for(int j=0;j<3;j++){
 auto&v=b.vertices[b.indices[k+j]];
 face.pt[j]=space(v.p);face.box.expand(face.pt[j]);
 face.u+=v.u*(1/3.f);face.v+=v.v*(1/3.f);}
 V n=cross(face.pt[1]-face.pt[0],face.pt[2]-face.pt[0]);
 if(dot(n,n)<1.e-16f)continue;
 face.normal=unit(n);faces.push_back(face);}
 }
 int build(int a,int b){
 int id=int(nodes.size());nodes.emplace_back();
 Node p;p.begin=a;p.end=b;
 for(int i=a;i<b;i++){p.box.expand(faces[i].box.lo);p.box.expand(faces[i].box.hi);}
 if(b-a>7){
 V d=p.box.hi-p.box.lo;
 int dim=d.x>d.y?(d.x>d.z?0:2):(d.y>d.z?1:2);
 auto center=[dim](const Face&f){V v=f.box.hi+f.box.lo;return dim==0?v.x:dim==1?v.y:v.z;};
 int m=(a+b)/2;
 nth_element(faces.begin()+a,faces.begin()+m,faces.begin()+b,[&](const Face&f,const Face&g){return center(f)<center(g);});
 p.left=build(a,m);p.right=build(m,b);}
 nodes[id]=p;return id;}
 template<class Callback>void visit(int a,int b,Callback&call)const{
 const Node&p=nodes[a],&q=nodes[b];if(!p.box.hits(q.box))return;
 if(a==b&&p.left>=0){
 visit(p.left,p.left,call);visit(p.right,p.right,call);visit(p.left,p.right,call);return;}
 if(p.left>=0&&p.end-p.begin>=q.end-q.begin){
 visit(p.left,b,call);visit(p.right,b,call);return;}
 if(q.left>=0){visit(a,q.left,call);visit(a,q.right,call);return;}
 for(int i=p.begin;i<p.end;i++)for(int j=a==b?i+1:q.begin;j<q.end;j++){
 V w;auto&f=faces[i],&g=faces[j];
 if(f.crosses(g,w)){if(f.part<g.part||(f.part==g.part&&f.v<=g.v))call(f,g,w);else call(g,f,w);}}}
 template<class Callback>void collide(Callback call){
 if(faces.empty())return;
 nodes.reserve(faces.size()/2);build(0,int(faces.size()));visit(0,0,call);}
};
}

