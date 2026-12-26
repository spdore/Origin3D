#pragma once
#include "geometry.h"
#include "measured.h"
// All time is in reference frames. Hard cuts are half-open intervals.
static constexpr int edits[] = {
 0,90,325,359,462,584,697,804,858,941,1035,1092,1161,
 1670,1745,1950,2210,2282,2563,2776,2879,3086,3177,3249,3351,3502,3551,3849,3964};
inline int shotNumber(float f){
 return clamp(int(upper_bound(begin(edits),end(edits),f)-begin(edits))-1,0,int(size(edits))-2);
}
// Integrate block motion, then remove the low-frequency movement already
// handled by camera splines. No estimate straddles an edit.
inline V shakeResidual(float f){
 int shot=shotNumber(f),first=edits[shot],last=edits[shot+1]-1;
 if(f<1161||f>=3502||(f>=1670&&f<2282))return {};
 auto velocity=[&](int k){
 if(k<=first||k>last)return V{};
 auto&t=observations[k];return V{t.dx/1104.f,t.dy/622.f,0};};
 auto deviation=[&](int n){
 V sum{},prior{},future{};
 float total=1;
 for(int i=1;i<=6;i++){
 prior=prior+velocity(n-i+1);future=future+velocity(n+i);
 float w=bell(i/3.4f);total+=2*w;
 sum=sum+(prior-future)*w;}
 return sum/total;};
 int k=int(f);float t=f-k;
 V d=mix(deviation(k),deviation(k+1),smooth(t));
 float damp=s(first+1,first+6,f)*s(last-1,last-6,f);
 float influence=f<1670?.882f:f>=2879&&f<3086?.45f:.76f;
 return d*(influence*damp*min(1.f,.032f/max(len(d),1e-8f)));
}
