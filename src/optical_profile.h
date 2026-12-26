#pragma once
#include "geometry.h"
// An optical model of the title card. Every component describes either
// an atmospheric lobe, an on-axis flare or an anamorphic streak.
struct BloomLobe {float x,y,width,height;};
static constexpr BloomLobe lobes[]={
 {0,0,100,100}, {-.611f,-.21f,.657f,.425f},{.625f,-.18f,.576f,.493f},{-.552f,.24f,.545f,.44f},{.518f,.26f,.621f,.437f},
 {0,0,1.465f,.384f},{0,.012f,1.586f,.159f},{0,.006f,2.431f,.082f},
 {-.391f,-.084f,.376f,.131f},{.374f,.077f,.439f,.117f},{-.231f,-.081f,.167f,.065f},{-.172f,-.083f,.126f,.037f},
 {-.096f,-.062f,.089f,.052f},{-.091f,.019f,.136f,.149f},{.026f,.041f,.293f,.269f},
 {-.012f,.007f,.142f,.105f},{-.01f,.012f,.078f,.064f},{-.01f,.009f,.042f,.039f},{-.008f,.008f,.017f,.018f},
 {.418f,.016f,.524f,.017f},{-.11f,.011f,.213f,.007f},{.713f,.027f,.223f,.048f},
 {.192f,-.311f,.276f,.316f},{-.174f,.32f,.294f,.346f}};
static constexpr int components=int(size(lobes));
static_assert(components==24,"update shader constant layout");
struct FlareKey{int frame;V amplitude[components];};
#ifndef FIT_LOBES
#include "optical_keys.h"
inline void emission(float frame,Row*param,Row*rgb){
 auto n=size(emissionKeys);
 int i=clamp(int((frame-3551)*.2f),0,int(n)-2);
 auto&a=emissionKeys[i],&b=emissionKeys[i+1];
 float t=ramp(float(a.frame),float(b.frame),frame);
 for(int j=0;j<components;j++){
 auto&q=lobes[j];param[j]={{q.x,q.y,1/q.width},1/q.height};
 rgb[j]={mix(a.amplitude[j],b.amplitude[j],t),0};}
}
#endif
