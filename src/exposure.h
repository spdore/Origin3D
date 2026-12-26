#pragma once
#include "scene.h"
#include "gpu.h"
#include "shutter.h"
namespace exposure{
inline void sample(Scene&sc,Renderer&g,Image*sub,float f,float rate){
 // The measured duty depends on the cut. Integrate five independent
 // perspective projections with joint subpixel / time jitter. Keep the
 // shutter fully inside the scene even at the first or last exposure.
 for(int j=0;j<int(size(jitter));j++){
 float t=timeAt(f,j,rate);
 sc.evaluate(t);sc.cam.shiftX+=jitter[j][1]/g.width;sc.cam.shiftY+=jitter[j][2]/g.height;
 g.render(sc.b,sc.cam,sc.light,t,0,sub[j].rtv.Get());}}
}
