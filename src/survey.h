#pragma once
#include "geometry.h"
namespace Survey {
inline Camera principal(V eye,V gem,V pixel,float focal,float roll){
 // A tilted pinhole camera with a fixed principal point. Invert the
 // measured sight line on the sphere before projecting the other anchors.
 float a=roll*rad,c=cosf(a),s=sinf(a);
 float u=(pixel.x-480)/focal,v=(270-pixel.y)/focal;
 float x=c*u-s*v,y=s*u+c*v;
 V ray=unit(gem-eye);
 float pitch=asinf(clamp(ray.y*sqrtf((1+x*x+y*y)/(1+y*y)),-1.f,1.f))-atanf(y);
 float yaw=atan2f(ray.x,-ray.z)-atan2f(x,cosf(pitch)-y*sinf(pitch));
 V dir{cosf(pitch)*sinf(yaw),sinf(pitch),-cosf(pitch)*cosf(yaw)};
 return Camera{eye,eye+dir*25.f,2*atanf(270.f/focal)/rad,roll};
}
struct CameraPose{
 float time;
 V eye;
 float focal,roll;
 V chest,look;
};
struct SetFit {V center;float yaw;V size;T world()const{return tr(center)*ry(yaw)*sc(size);}};
}

