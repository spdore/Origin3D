#pragma once
#include "geometry.h"
#include "timeline.h"
// The same multiplier applies to every point on a material, regardless of
// screen position, on every frame of the shot. Unit gain is the default.
struct SurfaceGain { int shot,material;V linear; };
#include "response_keys.h"
using SurfaceTable=array<V,64>;
inline SurfaceTable neutralGains(){
 SurfaceTable t;t.fill(white);return t;}
inline const SurfaceTable& lightingTable(float frame){
 static const SurfaceTable neutral=neutralGains();
 static const auto data=[](){
 array<SurfaceTable,size(edits)-1> v;
 v.fill(neutralGains());
 for(auto& m:surfaceGains)v[m.shot][m.material]=m.linear;
 return v;}();
 return frame<0?neutral:data[shotNumber(frame)];
}
