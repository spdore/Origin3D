#include "scene.h"
#include <memory>
// Native geometry only. No decoder, no runtime media assets. Host reads
// borrowed arrays before evaluating the next time sample on this thread.
namespace {
 thread_local unique_ptr<Scene> world;
 struct Draw{
 int kind,mat,start,count,first,triangles;
 const char*name;
 float basis[12];V tint;float seed;
 };
 thread_local vector<Draw> draws;
 thread_local vector<pair<int,int>> spans;
 thread_local array<float,38> view;
 static_assert(sizeof(Vertex)==32&&sizeof(Draw)==96);
}
#ifdef _WIN32
#define ABI extern "C" __declspec(dllexport)
#else
#define ABI extern "C" __attribute__((visibility("default")))
#endif
ABI int sceneAt(float f,int study,float orbit,float relight)try{
 if(!world){
 world=make_unique<Scene>();
 auto&b=world->b;
 spans.clear();
 for(auto&s:b.shapes){
 auto i=b.indices.begin()+s.first;
 if(!s.count){spans.emplace_back(0,0);continue;}
 auto [a,z]=minmax_element(i,i+s.count);
 spans.emplace_back(int(*a),int(*z-*a+1));}}
 Scene&sc=*world;sc.evaluate(f,study,orbit,relight);
 draws.clear();auto&b=sc.b;
 for(int k=0;k<int(b.shapes.size());k++){
 const auto&s=b.shapes[k];
 auto [first,count]=spans[k];
 if(!count)continue;
 for(auto&i:b.items[k]){
 auto&a=i.x.a;auto&c=i.y.a;auto&d=i.z.a;auto&p=i.o.a;
 Draw q={k,int(i.o.w),first,count,int(s.first),int(s.count/3),s.name.c_str(),
 {a.x,a.y,a.z,c.x,c.y,c.z,d.x,d.y,d.z,p.x,p.y,p.z},i.tint.a,i.tint.w};
 if(k==b.plume)q.mat=-1-int(i.o.w);
 draws.push_back(q);}}
 auto&cam=sc.cam;auto&light=sc.light;
 V r=cam.right(),up=cam.up(),fwd=cam.forward(),p=cam.eye,l=unit(light.sun),v=light.lamp,u=light.spark;
 view={p.x,p.y,p.z,r.x,r.y,r.z,up.x,up.y,up.z,fwd.x,fwd.y,fwd.z,cam.fov,cam.shiftX,cam.shiftY,
 l.x,l.y,l.z,light.exposure,light.fog,light.energy,v.x,v.y,v.z,light.distance,light.aperture,light.fade,
 u.x,u.y,u.z,light.lensGlare,float(light.card),float(b.vertices.size()),float(b.indices.size()),float(sc.hero.helmet.skin),float(sc.hero.palm),float(sc.hero.armLive[0].shape),float(sc.hero.legLive[1].shape)};
 return int(draws.size());
}catch(...){return -1;}
ABI const float* cameraData(){return view.data();}
ABI const Draw* sceneObjects(){return draws.data();}
ABI const Vertex* vertexData(){return world?world->b.vertices.data():nullptr;}
ABI const unsigned* indexData(){return world?world->b.indices.data():nullptr;}
ABI void releaseScene(){world.reset();draws.clear();spans.clear();}

