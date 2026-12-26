#pragma once
#include "geometry.h"
// Discrete membrane relaxation over a fixed edge graph. Vertices duplicated
// at UV boundaries share one position and one area-weighted surface normal.
// Only an interior band moves, so attachment loops remain exact.
struct Junction{
 struct Ring{int begin,n,total,first,count;};
 struct Node{int at;int neighbor[8];short count;bool movable;};
 struct Bind{int index,node;};
 struct Face{int a,b,c,d;};
 vector<Node> nodes;
 vector<Bind> refs;
 vector<Face> faces;
 vector<V> p,tmp;
 vector<int> sorted;
 map<int,int> ids;
 int index(int v,bool canMove){
 auto [it,created]=ids.emplace(v,int(nodes.size()));
 if(created)nodes.push_back({v,{},0,canMove});
 return it->second;}
 void link(int a,int b){
 if(a==b)return;
 Node&n=nodes[a];
 for(int j=0;j<n.count;j++)if(n.neighbor[j]==b)return;
 if(n.count>=8)throw runtime_error("junction valence");
 n.neighbor[n.count++]=b;}
 template<class Weld>void strip(Batch::Section q,int lo,int hi,Weld weld,bool freezeStart=false,bool relaxEnd=false,int x0=-1,int x1=-1,int y0=-1,int y1=-1){
 for(int i=lo;i<=hi;i++)for(int j=0;j<=q.n;j++){
 auto num=[&](int i,int j){
 int r=weld(i,j==q.n?0:j);
 int abs=r<0?q.base+i*(q.n+1)+(j==q.n?0:j):r;
 return index(abs,(i<hi||relaxEnd)&&(i>lo||!freezeStart));};
 int a=num(i,j);refs.push_back({q.base+i*(q.n+1)+j,a});
 if(i==hi||j==q.n||(j>=x0&&j<x1&&i>=y0&&i<y1))continue;
 int b=num(i,j+1),c=num(i+1,j+1),d=num(i+1,j);
 faces.push_back({a,b,c,d});
 link(a,b);link(b,a);link(b,c);link(c,b);link(c,d);link(d,c);link(d,a);link(a,d);}}
 void prepare(){
 for(int i=0;i<int(nodes.size());i++){
 auto&n=nodes[i];
 if(n.count==0){n.movable=false;continue;}
 if(n.count<2)throw runtime_error("junction degree");
 if(n.movable)sorted.push_back(i);}
 p.resize(nodes.size());tmp.resize(nodes.size());ids.clear();}
 void relax(Batch&b,int count){
 auto v=b.vertices.data();
 for(int i=0;i<int(nodes.size());i++)p[i]=tmp[i]=v[nodes[i].at].p;
 for(int pass=0;pass<count;pass++){
 for(int i:sorted){
 auto&n=nodes[i];auto j=n.neighbor;
 if(n.count==4){
 auto avg=p[j[0]]+p[j[1]]+p[j[2]]+p[j[3]];
 tmp[i]=(p[i]+avg)*.2f;
 }else{V g=p[i];for(int k=0;k<n.count;k++)g=g+p[j[k]];
 tmp[i]=g/(1+n.count);}}
 swap(p,tmp);}
 fill(tmp.begin(),tmp.end(),V{});
 for(auto f:faces){
 V normal=cross(p[f.c]-p[f.a],p[f.d]-p[f.b]);
 tmp[f.a]=tmp[f.a]+normal;tmp[f.b]=tmp[f.b]+normal;tmp[f.c]=tmp[f.c]+normal;tmp[f.d]=tmp[f.d]+normal;}
 for(int i:sorted){V n=unit(tmp[i]);tmp[i]=dot(n,n)>.5f?n:v[nodes[i].at].n;}
 for(auto r:refs)if(nodes[r.node].movable){
 v[r.index].p=p[r.node];v[r.index].n=tmp[r.node];}}
};
