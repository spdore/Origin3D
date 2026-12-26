#pragma once
#include "timeline.h"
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
// Four additional samples around the frame center. The renderer and CPU
// collision checks must use identical exposure times at hard cuts.
inline constexpr float jitter[][3]={
 {-.406f,-.326f,.171f},{-.194f,.163f,.377f},{.194f,-.176f,-.365f},{.406f,.341f,-.183f}};
inline float timeAt(float f,int j,float rate=24.f){
 int shot=shotNumber(f);
 float duration=model(f).duty*24.f/rate;
 return clamp(f+jitter[j][0]*duration,float(edits[shot]),float(edits[shot+1])-.002f);
}
}
