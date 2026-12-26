#pragma once
#include "geometry.h"
#include "timeline.h"
// Only global tone-curve controls, no screen coordinates and no image samples.
struct ColorKey{int first,last;V knots[7];};
#include "palette.h"
void adjust(float frame,Row*grade){
 constexpr float grid[]={0,.1f,.22f,.36f,.56f,.8f,1};
 for(int j=0;j<7;j++)grade[j]={white*grid[j],grid[j]};
 if(frame<0)return;
 // No interpolation across scene boundaries. Midpoint weights vary at the
 // actual display time, so grading cannot introduce a second 24 Hz cadence.
 auto mid=[](const ColorKey&key){return .5f*(key.first+key.last-1);};
 int shot=shotNumber(frame);
 for(int i=0;i<int(size(keys));i++){
 auto&key=keys[i];if(frame<key.first||frame>=key.last)continue;
 int a=i,b=i;
 if(frame<mid(key)&&i>0&&keys[i-1].first>=edits[shot])a--;
 if(frame>=mid(key)&&i+1<int(size(keys))&&keys[i+1].last<=edits[shot+1])b++;
 float t=a==b?0:s(mid(keys[a]),mid(keys[b]),frame);
 for(int j=0;j<7;j++)grade[j].a=mix(keys[a].knots[j],keys[b].knots[j],t);
 return;
 }
}
