#pragma once
#include "geometry.h"
// Per key: optical-axis shift and dorsal light gain only.
struct PulseKey { int frame; V control; };
#ifndef FITTING_PULSE
#include "pulse_keys.h"
inline V pulseCorrection(float f){
 if(f<2437||f>=3453||(f>=2776&&f<3396))return {0,0,1};
 auto e=end(pulseKeys);
 auto q=upper_bound(begin(pulseKeys),e,f,[](float v,const PulseKey&p){return v<p.frame;});
 if(q==begin(pulseKeys))return {0,0,1};
 auto&p=q[-1];
 if(q==e||q->frame-p.frame>2)return p.control;
 return mix(p.control,q->control,(f-p.frame)/(q->frame-p.frame));
}
#endif
