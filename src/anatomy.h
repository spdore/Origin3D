#pragma once
#include "geometry.h"

// The section parameter runs from the occiput to the nose. Mouth edges,
// orbital socket, brow bone and the folds of the cheeks share one topology.
namespace anatomy {
inline float fold(float x,float width,float back=.76f) {
 return bell((x-.78f*width)/(1.12f*width))-back*bell((x+.51f*width)/(.57f*width));
}
inline float shell(float x,float y,float z) {
 float warp=sin(5.18f*z+3.53f*y+1.16f*x);
 float line=6.37f*z+3.241f*y-1.53f*x+.812f*warp;
 float fang=sin(4.113f*line+.423f*sinf(16*x+21*y));
 float crease=powf(sat(.5f+.5f*fang),3.38f);
 float crossfold=sin(9.17f*x+7.26f*y+2*warp+1.6f*sinf(8.2f*z));
 float muscle=sin(5.49f*x-4.58f*z+6.24f*y)*cosf(3.67f*x+4.33f*y+2.42f*z);
 float broken=sin(28.31f*x+15.12f*y-12.62f*z)+sin(36.51f*z+31.29f*x+29.94f*y);
 return 1+.031f*muscle+.022f*crossfold+.012f*warp-.036f*crease*(.86f+.14f*crossfold)+.0046f*broken;
}
inline V skull(float a,float c,float t) {
 // x half-width, underside y, crown y
 auto q=path(t,{{0,{.01f,.71f,.72f}},{.09f,{4.61f,-3.17f,4.8f}},{.23f,{6.92f,-4.48f,6.705f}},{.34f,{7.18f,-4.16f,7.117f}},{.443f,{6.845f,-3.475f,6.938f}},{.497f,{6.249f,-1.95f,6.68f}},{.555f,{5.769f,-1.093f,6.22f}},{.672f,{4.93f,-1.257f,5.053f}},{.762f,{4.37f,-1.41f,4.38f}},{.879f,{3.65f,-1.29f,4.193f}},{.938f,{2.89f,-1.17f,3.705f}},{.98f,{1.874f,-.775f,2.917f}},{1,{.009f,.719f,.721f}}});
 float z=22.7f*t-9.49f;
 float h=.5f-.5f*c;
 float y=mix(q.y,q.z,h);
 float side=abs(a);
 float aa=.051f*sinf(y*3.3f+z*.63f)+.071f*sinf(z*2.3f-y*1.35f);
 float orbital=bell((z-7.07f)/1.24f);
 float forward=bell((z-9.33f)/3.54f);
 float socket=orbital*bell((y-2.23f)/.89f);
 float brow=bell((z-6.76f)/2.11f)*bell((y-3.24f-.289f*(z-6.72f)+aa)/.566f);
 float cheek=bell((z-4.29f)/1.823f)*bell((y-.13f)/2.391f);
 float lower=bell((y-.292f-.15f*sinf(.75f*z)-.43f*orbital)/.406f);
 float nasolabial=bell((z-5.73f+.34f*y+.117f*y*y)/.281f)*bell(y/1.97f);
 float folds=0;
 float arc=z+.324f*y-.137f*y*y+.356f*sinf(.689f*y+z*.13f)+aa;
 for(int i=0;i<7;i++) {
 float start=-3.38f+1.39f*i+.314f*noise(i+72);
 float amplitude=.301f+.259f*noise(i+12);
 float width=.412f+.17f*noise(i+128);
 float center=1.33f+1.87f*noise(i+201);
 folds+=amplitude*fold(arc-start,width)*bell((y-center)/3.71f);
 }
 float wave=sin(6.8f*z-1.1f*y*y+1.7f*y+.832f*sinf(4.11f*y+.74f*z));
 float fissure=-.178f*powf(.5f+.5f*wave,4.5f)*bell((z-.451f)/5.92f);
 float hide=.071f*sinf(7.7f*y+2.71f*z+1.72f*sinf(3.55f*z))+.051f*sinf(z*9.176f+3.42f*y);
 float offset=1.34f*brow-.83f*socket+.619f*cheek-.648f*nasolabial+folds+fissure+hide;
 offset+=forward*(.46f*lower-.197f*bell((y-.912f)/.3f));
 float r=s(.008f,.155f,t)*s(1,.957f,t);
 float lip=s(.502f,.717f,t);
 float width=side*(1+lip*.118f*(1-h));
 // Near the upper lip the cross section is softly squared.
 width=mix(width,powf(sat(width),.52f),lip*(1-h)*.857f);
 float x=width*q.x+side*offset*r;
 float crest=.82f*bell((z-3.63f)/4.57f)*bell(x/1.28f);
 y+=r*(-c*(.42f*offset+hide)+crest*s(.66f,1,h));
 y+=forward*(.778f*bell(x/1.67f)*h-.137f*sinf(2.62f*z+1.97f*x)*(1-h));
 float nose=bell((z-11.99f)/.876f)*bell((x-1.539f)/.613f)*bell((y-2.06f)/.748f);
 z-=.42f*nose;
 return {a>0?x:-x,y,z};
}
inline V mandible(float a,float c,float t) {
 auto q=path(t,{{0,{.03f,0,.025f}},{.08f,{2.76f,-1.62f,1.226f}},{.2f,{5.032f,-2.156f,1.6f}},{.27f,{5.11f,-2.7f,1.56f}},{.49f,{4.74f,-2.417f,1.11f}},{.759f,{3.983f,-2.08f,.996f}},{.85f,{3.459f,-2.308f,1.09f}},{.933f,{2.63f,-1.985f,1.254f}},{.982f,{1.433f,-1.384f,.92f}},{1,{.015f,.065f,.072f}}});
 float z=16.63f*t-4.183f;
 float h=.5f-.5f*c;
 float y=mix(q.y,q.z,h);
 float angle=z*1.23f+y*1.73f+sin(2*y+z);
 float fold0=fold(y+.17f*sin(z*1.72f)-.51f,.351f);
 float g=fold(y-.1f*z+.98f+.124f*sinf(1.84f*z),.329f);
 float ridges=.178f*fold0+.206f*g+.085f*sinf(6.33f*angle)*bell((z-3.3f)/4.63f)+.04f*sinf(9.16f*z-6.18f*y);
 float width=powf(abs(a),.741f);
 float p=s(.006f,.08f,t)*s(1,.954f,t);
 y+=p*(.136f*sinf(4.18f*z+.66f*angle)-c*(.122f*fold0+.147f*g));
 return {(a>0?1:-1)*width*(q.x+ridges*p),y,z};
}
inline V horn(float a,float c,float v) {
 float vein=sinf(11.04f*a+1.62f*sin(v*9.61f)+5.03f*c)+.51f*sinf(a*26.27f+v*11.73f+8.539f*c);
 float streak=.084f*vein;
 float round=powf(1-v,.728f);
 float rib=.066f*sin(72*v+1.83f*vein);
 float r=round*(1+streak+rib+.19f*bell((v-.194f)/.22f));
 float hook=.36f*v*v*v+.014f*sin(v*6.26f);
 return {a*r,v,hook+c*r*.22f};
}
}

