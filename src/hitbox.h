#pragma once
#include "hero.h"
#include "intersect.h"
#include <string_view>

// Contact broad phase. A box owns a disjoint range of triangle indices.
// Adjacent ranges share the boundary ring so that bent joints have no gaps.
namespace hitbox {
using Actor=Batch::Actor;
enum class Check {actors,buildings,body,street};
constexpr float skin=1.e-4f;
struct Box {
 T frame{};
 V half{};
 float radius(V axis)const{
  return half.x*abs(dot(frame.x,axis))+half.y*abs(dot(frame.y,axis))+half.z*abs(dot(frame.z,axis));
 }
 float bottom()const{return frame.o.y-radius(Y);}
 float volume()const{return 8*half.x*half.y*half.z;}
 bool contains(V point)const{
  V q=frame.unrot(point-frame.o);
  return abs(q.x)<=half.x && abs(q.y)<=half.y && abs(q.z)<=half.z;
 }
 bool overlaps(const Box&other)const{
  V d=other.frame.o-frame.o;
  auto separate=[&](V n){
   return abs(dot(d,n))>radius(n)+other.radius(n)+skin;};
  const V a[]={frame.x,frame.y,frame.z};
  const V b[]={other.frame.x,other.frame.y,other.frame.z};
  for(auto n:a)if(separate(n))return false;
  for(auto n:b)if(separate(n))return false;
  // Edge/edge axes are essential for thin claws crossing a tilted limb.
  // Parallel edges give a zero vector, which cannot separate the boxes.
  for(auto u:a)for(auto v:b)if(separate(cross(u,v)))return false;
  return true;
 }
};
struct Part {
 Batch::Solid source;
 unsigned first,count;
 Box box;
};
inline V position(const Instance&o,V p){
 // Match the lower face displacement in shaders.h before fitting a helmet.
 if(int(o.o.w)==Head){
  float w=s(1.11f,1.89f,p.z)*(1-s(.71f,1.19f,abs(p.x)));
  float drop=.226f*o.tint.w*w*s(.065f,-.082f,p.y+.879f+.152f*p.x*p.x);
  p.y-=drop;p.z-=.172f*drop;
 }
 return T{o.x.a,o.y.a,o.z.a,o.o.a}(p);
}
inline T basis(V along,V across){
 if(dot(along,along)<1.e-12f)along=Y;
 V y=unit(along),z=cross(across,y);
 if(dot(z,z)<1.e-12f)z=cross(abs(y.x)<.9f?X:Z,y);
 z=unit(z);
 return {cross(y,z),y,z,{}};
}
// A tilted box can dip through the street while every vertex clears it.
// Refit from the mesh at each trial orientation. Clipping to y=0 here
// would hide real penetrations and invalidate the broad phase.
template<class Fit> Box groundFit(T axes,Fit enclose){
 Box best{};
 for(V edge:{axes.x,axes.y,axes.z}){
  // Keep the long axis of a claw or tail segment tight in plan view.
  if(abs(edge.y)>.9999f)continue;
  Box level=enclose(basis(Y,edge));
  if(!best.half.x||level.volume()<best.volume())best=level;
 }
 if(best.bottom()<-2*skin)return best; // The mesh itself is below ground.
 // When a corner barely grazes the ground, a small tilt often fits
 // better than a horizontal base. Try the shortest turn for each face.
 for(V n:{axes.x,axes.y,axes.z}){
  if(n.y<0)n=-n;
  float low=0,high=1;
  for(int i=0;i<7;i++){
   float t=.5f*(low+high);
   V up=unit(mix(n,Y,t)),k=cross(n,up);
   auto turn=[&](V v){V q=cross(k,v);return v+q+cross(k,q)/(1+dot(n,up));};
   Box tilted=enclose({turn(axes.x),turn(axes.y),turn(axes.z),{}});
   if(tilted.bottom()<-2*skin)low=t;
   else{
    high=t;
    if(tilted.volume()<best.volume())best=tilted;
   }
  }
 }
 return best;
}
struct Frame{
 const Batch& b;
 vector<Part> parts;
 vector<int> hero,beast,buildings,street;
 explicit Frame(const Batch&batch,const HeroRig&rig):b(batch){
  if(!b.captureSolids)throw runtime_error("enable captureSolids before evaluating the pose");
  for(const auto&src:b.solids)fit(src,rig);
 }
 V point(const Part&part,unsigned i)const{
  const auto&src=part.source;
  return position(b.items[src.shape][src.instance],b.vertices[b.indices[part.first+i]].p);
 }
 // Match crossing mode 2. The rigid helmet and the chest ornament are
 // separate assemblies. Both are included in actor and building tests.
 vector<int> body()const{
  vector<int> ids;
  for(int i:hero){
   string_view group=parts[i].source.group;
   if(group!="helmet"&&group!="timer")ids.push_back(i);
  }
  return ids;
 }
 template<class Callback> void collide(Callback report,Check check=Check::actors,bool broadPhase=true)const{
  const bool set=check==Check::buildings||check==Check::street,self=check==Check::body;
  if(check==Check::street&&!b.captureStreet)throw runtime_error("enable captureStreet before evaluating the pose");
  if(check==Check::buildings&&!b.captureBuildings)throw runtime_error("enable captureBuildings before evaluating the pose");
  vector<int> first=self?body():hero;
  if(set)first.insert(first.end(),beast.begin(),beast.end());
  const auto&second=self?first:check==Check::street?street:check==Check::buildings?buildings:beast;
  if(first.empty()||second.empty())return;
  meshQA::Tree t;
  auto append=[&](int id){
   auto&p=parts[id];
   for(unsigned k=0;k<p.count;k+=3){
    meshQA::Face face{};face.part=id;
    for(int j=0;j<3;j++){
     face.pt[j]=point(p,k+j);face.box.expand(face.pt[j]);}
    V n=cross(face.pt[1]-face.pt[0],face.pt[2]-face.pt[0]);
    if(dot(n,n)<1.e-16f)continue;
    face.normal=unit(n);t.faces.push_back(face);
   }
  };
  auto emit=[&](const meshQA::Face&a,const meshQA::Face&c,V p){
   int i=a.part,j=c.part;
   Actor aSide=parts[i].source.actor;
   if(!self&&(set?(aSide==Actor::building||aSide==Actor::street):aSide==Actor::beast))swap(i,j);
   report(i,j,p);
  };
  if(!broadPhase){
   // Independent reference pass, with no box tests or per-box trees.
   for(int i:first)append(i);
   if(self){t.collide(emit);return;}
   int split=int(t.faces.size());
   for(int j:second)append(j);
   if(!split||split==int(t.faces.size()))return;
   int left=t.build(0,split),right=t.build(split,int(t.faces.size()));
   t.visit(left,right,emit);
   return;
  }
  // Build one tree on first use of each surviving part. A folded surface
  // can cross itself inside a single box, even if no other box touches it.
  vector<int> roots(parts.size(),-2);
  auto root=[&](int id){
   auto&n=roots[id];
   if(n==-2){
    int start=int(t.faces.size());
    append(id);
    int end=int(t.faces.size());
    n=start==end?-1:t.build(start,end);
   }
   return n;
  };
  for(int i:first)for(int j:second){
   if(self&&j<i)continue;
   if(i!=j&&!parts[i].box.overlaps(parts[j].box))continue;
   int left=root(i),right=root(j);
   if(left>=0&&right>=0)t.visit(left,right,emit);
  }
 }
private:
 void fit(Batch::Solid src,const HeroRig&rig){
  const auto&o=b.items[src.shape][src.instance];
  const auto&s=b.shapes[src.shape];
  if(!s.count)return;
  auto add=[&](const char*name,unsigned first,unsigned count,T axes){
   auto ref=src;ref.group=name;
   Part p{ref,s.first+first,count,{}};
   auto enclose=[&](T t){
    meshQA::Box local;
    for(unsigned i=0;i<count;i++)local.expand(t.unrot(point(p,i)-o.o.a));
    t.o=o.o.a+t.rot((local.hi+local.lo)*.5f);
    return Box{t,(local.hi-local.lo)*.5f+white*skin};
   };
   p.box=enclose(axes);
   if((src.actor==Actor::hero||src.actor==Actor::beast)&&p.box.bottom()<-2*skin)
    p.box=groundFit(axes,enclose);
   auto&list=src.actor==Actor::hero?hero:src.actor==Actor::beast?beast:src.actor==Actor::street?street:buildings;
   list.push_back(int(parts.size()));
   parts.push_back(p);
  };
  // The axes follow the posed rings rather than the bind pose. Compute the
  // extents from every referenced vertex after deformation and seam relaxation.
  auto split=[&](Batch::Section mesh,initializer_list<pair<int,const char*>> bands){
   if(s.count!=unsigned(mesh.m*mesh.n*6))throw runtime_error("unexpected limb topology");
   auto ring=[&](int row){
    V c{};int first=mesh.base+row*(mesh.n+1);
    for(int i=0;i<mesh.n;i++)c=c+b.vertices[first+i].p;
    return c/float(mesh.n);
   };
   int last=0;
   for(auto [stop,name]:bands){
    if(stop<=last||stop>mesh.m)throw runtime_error("invalid collision band");
    V a=ring(last),z=ring(stop);
    V edge=b.vertices[mesh.base+last*(mesh.n+1)+mesh.n/4].p;
    T object{o.x.a,o.y.a,o.z.a,{}};
    add(name,last*mesh.n*6,(stop-last)*mesh.n*6,basis(object.rot(z-a),object.rot(edge-a)));
    last=stop;
   }
   if(last!=mesh.m)throw runtime_error("incomplete collision bands");
  };
  T axes=basis(o.y.a,o.x.a);
  if(src.actor==Actor::hero)for(int k=0;k<2;k++){
   const auto&leg=rig.legLive[k];
   const auto&arm=rig.armLive[k];
   if(src.shape==leg.shape){
    auto thigh=k?"right_thigh":"left_thigh",shin=k?"right_shin":"left_shin";
    split(leg,{{torsoForm::Pelvis::join,thigh},{30,thigh},{38,k?"right_knee":"left_knee"},{50,shin},{leg.m,shin}});
    return;
   }
   if(src.shape==arm.shape){
    auto upper=k?"right_upper_arm":"left_upper_arm",fore=k?"right_forearm":"left_forearm";
    split(arm,{{20,upper},{36,upper},{46,k?"right_elbow":"left_elbow"},{59,fore},{arm.m,fore}});
    return;
   }
   if(src.shape==rig.glove[k].palm.shape)axes=basis(rig.handPose[k].y,rig.handPose[k].x);
   for(auto&finger:rig.glove[k].tube)if(src.shape==finger.shape){
    split(finger,{{24,src.group},{40,src.group},{finger.m,src.group}});
    return;
   }
  }
  add(src.group,0,s.count,axes);
 }
};
}
