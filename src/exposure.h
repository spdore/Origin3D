#pragma once
#include "scene.h"
#include "gpu.h"
namespace exposure{
struct Sensor {int first;float spread,duty;};
#include "sensor_keys.h"
static_assert(size(sensors)+1==size(edits),"sensor list");
inline bool story(int f){
 int first=edits[shotNumber(float(f))];
 return first>=90&&first!=1670&&first!=2210&&first!=3177&&first<3502;}
inline const Sensor& model(float f){
 int i=shotNumber(f);
 if(sensors[i].first!=edits[i])throw runtime_error("stale exposure data");
 return sensors[i];}
inline void sample(Scene&sc,Renderer&g,Image*sub,float f,float rate){
 // The measured duty depends on the cut. Integrate five independent
 // perspective projections with joint subpixel / time jitter. Keep the
 // shutter fully inside the scene even at the first or last exposure.
 int shot=shotNumber(f);
 float duration=model(f).duty*24.f/rate;
 constexpr float xy[4][3]={{-.406f,-.326f,.171f},{-.194f,.163f,.377f},{.194f,-.176f,-.365f},{.406f,.341f,-.183f}};
 for(int j=0;j<4;j++){
 float t=clamp(f+xy[j][0]*duration,float(edits[shot]),float(edits[shot+1])-.002f);
 sc.evaluate(t);sc.cam.shiftX+=xy[j][1]/g.width;sc.cam.shiftY+=xy[j][2]/g.height;
 g.render(sc.b,sc.cam,sc.light,t,0,sub[j].rtv.Get());}}
}
