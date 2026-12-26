#pragma once
#include "timeline.h"
#include "format.h"
// A patch is attached to a mesh parameterisation or an environmental
// direction. Two smooth low-frequency grids, shared across an entire
// camera take. No pixel in these grids addresses a screen location.
namespace field{
constexpr int dim=28,count=dim*dim,slots=32,planes=slots*2,depth=planes*(size(edits)-1);
static_assert(depth<=2048);
struct Sample{int shot,material;array<U,count*2> stops;};
constexpr U zero=0x808080;
#include "field_keys.h"
inline bool has(int scene){
 static const auto enabled=[](){
 array<bool,size(edits)-1> a{};
 for(auto&q:charts)if(q.material)a[q.shot]=true;
 return a;}();
 return enabled[scene];}
inline U encode(V x){
 auto v=[](float c){return unsigned(roundf(clamp(c,-3.f,3.f)*42.3f)+128.f);};
 return v(x.x)|(v(x.y)<<8)|(v(x.z)<<16);}

}
