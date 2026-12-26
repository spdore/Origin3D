#pragma once
#include "geometry.h"
#include "timeline.h"
// Degree-two directional radiance. Each shot shares a bounded 9-coefficient
// correction for each finish, never a per-frame image or a UV colour cache.
namespace radiance{
constexpr int classes=12,bands=9;
using Basis=array<float,bands>;
using Field=array<Row,classes*bands>;
struct LightKey{int shot,slot;V value[bands];};
#include "radiance_keys.h"
inline const Field& sample(float f){
 static const Field unit{};
 if(f<0)return unit;
 static const auto data=[](){
 array<Field,size(edits)-1> tab{};
 for(const auto&k:keys)if(k.slot>0&&k.slot<classes)for(int j=0;j<bands;j++)
 tab[k.shot][k.slot*bands+j]={k.value[j],1.f};
 return tab;}();
 return data[shotNumber(f)];
}
inline Basis basis(V p){
 float x=p.x,y=p.y,z=p.z;
 return {1,x,y,z,2*x*y,2*y*z,2*z*x,x*x-y*y,1.5f*z*z-.5f};
}
inline V unproject(unsigned tag){
 float x=float(tag&255)/127.5f-1,y=float(tag>>8&255)/127.5f-1,z=1-abs(x)-abs(y);
 if(z<0){float h=x;x=copysignf(1-abs(y),x);y=copysignf(1-abs(h),y);}
 return unit({x,y,z});
}
}

