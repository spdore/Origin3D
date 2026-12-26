#pragma once
#include "geometry.h"
#include "portrait.h"

// Analytic shell in head coordinates.  The same orbital curve bounds the
// recess in the face, the gasket and the outer edge of the emitting lens.
namespace shell {
inline float sq(float x){return x*x;}
inline V cranium(float y){
 // Half-width, anterior and posterior extent.  A tight turn beneath the
 // mandibular arch keeps the jaw from forming a second sphere on the neck.
 return path(y,{
 {-2.58f,{.001f,1.43f,1.425f}},
 {-2.527f,{.473f,1.692f,.871f}},
 {-2.413f,{.817f,1.768f,.193f}},
 {-2.24f,{1.207f,1.832f,-.382f}},
 {-1.901f,{1.458f,1.919f,-.961f}},
 {-1.57f,{1.582f,1.915f,-1.303f}},
 {-1.21f,{1.704f,1.926f,-1.589f}},
 {-.922f,{1.768f,1.975f,-1.758f}},
 {-.438f,{1.853f,2.013f,-1.973f}},
 {.039f,{1.88f,2.017f,-2.092f}},
 {.464f,{1.912f,1.976f,-2.15f}},
 {.839f,{1.912f,1.894f,-2.116f}},
 {1.243f,{1.813f,1.702f,-1.985f}},
 {1.721f,{1.58f,1.365f,-1.714f}},
 {2.104f,{1.204f,.904f,-1.283f}},
 {2.369f,{.754f,.455f,-.826f}},
 {2.492f,{.402f,.125f,-.51f}},
 {2.54f,{.001f,-.179f,-.181f}}});
}
using Portrait::Optics;
inline float opticalCenter(float a,const Optics&c=Portrait::glass){return c.lift+c.slope*a+c.camber*a*a;}
inline float opening(float a,float t,const Optics&c=Portrait::glass){
 return c.height*(1-c.oval*a*a)*(1+.046f*a)*(t>0?1.037f:1.f);}
inline float orbit(float x,float y){
 const auto&c=Portrait::glass;
 float a=(abs(x)-c.spread)/c.width,t=y-opticalCenter(a);
 float b=t/max(.11f,opening(a,t));
 return sqrtf(a*a+b*b);}
inline float cheeks(float x,float y){
 float a=abs(x);
 float line=1.2191f+.158f*y+.037f*y*y;
 float pad=bell((a-1.048f)/.553f)*bell((y+.27f-.235f*a)/.49f);
 float arc=.297f+.131f*a+.131f*sq(a-1.046f);
 float brow=bell((y-arc-.385f)/.356f)*bell((a-1.07f)/.761f);
 float malar=bell((y+.275f+.152f*(a-1.41f))/.218f)*bell((a-1.33f)/.535f);
 float plane=bell((a-line)/.272f)*bell((y+1.017f)/.79f);
 float fold=bell((a-line+.116f)/.116f)*bell((y+1.13f)/.477f);
 float bridge=.197f*bell(a/.322f)*bell((y+.041f)/.669f);
 float suture=.036f*bell((a-.17f+.047f*y)/.053f)*bell((y-.25f)/.567f);
 float jaw=.142f*bell((a-.587f)/.571f)*bell((y+1.81f)/.552f);
 return .12f*pad+.144f*brow+.045f*malar-.088f*plane-.038f*fold+bridge-suture+jaw;
}
inline float visorBase(float x,float y,V r){
 float nx=x/max(.01f,r.x);
 float d=sqrtf(sat(1-nx*nx));
 return .5f*(r.y+r.z)+.5f*(r.y-r.z)*d+cheeks(x,y)*s(.022f,.43f,d);}
inline float chin(float x,float y){
 float a=abs(x);
 float f=1-s(.66f,.947f,a);
 float center=-.879f-.152f*x*x+.011f*bell(a/.12f);
 float q=(y-center)/(.31f+.69f*sqrtf(sat(1-sq(a/.938f))));
 float slot=bell(q/.119f);
 float upper=bell((q-.088f)/.077f);
 float lower=bell((q+.168f)/.085f);
 float cut=bell((q+.332f)/.091f);
 float mentum=.172f*bell(a/.514f)*bell((y+1.775f)/.332f);
 float notch=.038f*bell(a/.048f)*bell((y+1.693f)/.387f);
 float muzzle=bell(a/.872f)*bell((y+1.14f)/.524f);
 float rim=bell((a-.879f+.087f*sq(y+1.256f))/.055f)*bell((y+1.19f)/.253f);
 float channel=bell((a-.442f-.368f*(y+2.f))/.089f)*bell((y+1.647f)/.43f);
 float block=.101f*s(.63f,.44f,a)*s(-2.16f,-1.96f,y)*s(-1.337f,-1.514f,y);
 float bridge=.139f*bell(a/.172f)*bell((y+1.536f)/.224f);
 return .119f*muzzle+f*(.137f*upper-.268f*slot+.181f*lower-.132f*cut)-.069f*rim+mentum+notch-.082f*channel+block+bridge;
}
inline V surface(float x0,float z0,float t){
 // cosine sampling around both poles
 float y=-.02f+2.56f*sinf(PI*(t-.5f));
 V r=cranium(y);
 float x=x0*r.x,z=.5f*(r.y+r.z)+z0*(r.y-r.z)*.5f;
 float a=abs(x),front=s(.022f,.43f,z0);
 float edge=orbit(x,y);
 float bowl=-.123f*(1-s(.717f,1.24f,edge));
 float line=-.042f*bell((edge-1.048f)/.073f)+.031f*bell((edge-1.206f)/.159f);
 float hollow=.031f*bell((edge-1.417f)/.204f)*s(.51f,-.14f,y);
 z+=front*(cheeks(x,y)+chin(x,y)+bowl+line-hollow);
 float temporal=bell((y-.167f)/.683f)*bell((z+.43f)/.539f);
 x*=1-.029f*temporal+.026f*bell((y+.722f+.252f*z)/.432f)*bell((z-.792f)/.63f);
 // One continuous keel from the glabella to the occiput.
 float angle=atan2f(y-.066f,z+.17f);
 float u=angle/(PI*.5f);
 float w=.085f+.126f*s(-.047f,.943f,u)-.084f*s(1,2,u);
 float height=(.054f+.135f*s(-.136f,.169f,u)+.228f*bell((u-.83f)/.373f))*s(-.614f,.21f,u)*s(2.09f,1.476f,u);
 float ridge=.45f*bell(a/w)+.55f*bell(a/(.335f*w+.014f));
 float flank=bell((a-1.18f*w)/(.36f*w+.017f));
 float d=height*(ridge-.052f*flank);
 z+=d*cosf(angle);y+=d*sinf(angle);
 y+=.232f*s(-1.19f,-2.51f,y);
 return {x,y,z};
}
inline V lens(float u,float v,bool gasket,const Optics&c=Portrait::glass){
 float angle=(u-.5f)*2*PI;
 float r=gasket?mix(.873f,1.117f,v):v*.974f;
 float a=r*cosf(angle),b=r*sinf(angle);
 float x=c.spread+c.width*a;
 float y=opticalCenter(a,c)+opening(a,b,c)*b;
 float z=visorBase(x,y,cranium(y));
 float bevel=c.depth*powf(sat(1-v*v),.813f)-.018f-.026f*a+c.wrap*a*(1-v*v);
 float inner=-.037f+.055f*bell((v-.553f)/.288f)-.062f*s(.763f,1,v);
 return {x,y,z+(gasket?inner:bevel)};
}
inline V ear(float x,float z,float v){
 // Smoothly rolled, trapezoidal side plate with a recessed center.
 V a=path(v,{{0,{.09f,.09f,-.119f}},{.165f,{.985f,.981f,-.096f}},
 {.31f,{1,1,.012f}},{.51f,{.908f,.906f,.081f}},
 {.652f,{.749f,.752f,.094f}},{.708f,{.705f,.704f,.069f}},
 {.811f,{.677f,.68f,.024f}},{1,{.003f,.003f,.019f}}});
 float ly=.555f*a.x*x, lz=.434f*a.y*z;
 float e=abs(x*z);
 float bevel=.991f+.361f*e*e;
 return {1.955f+a.z-.124f*lz*lz-.151f*ly*ly,ly*bevel+.053f,lz*bevel+.174f*ly-.267f};
}
struct Head{
 int skin,glass,rim,plate,inset;
 Head(Batch&b){
 skin=b.lathe("mask | continuous keel, malar and mandible",208,176,surface);
 rim=b.start("mask | orbital gasket");
 b.grid(76,14,[](float u,float v){return lens(u,v,true);},true);b.end();
 glass=b.start("mask | convex opal lens");
 b.grid(78,21,[](float u,float v){return lens(u,v,false);},true);b.end();
 plate=b.lathe("mask | rolled auricular rim",64,28,ear);
 inset=b.start("mask | acoustic openings");
 for(int j=-2;j<=2;j++){
 float w=.196f-.032f*abs(j);
 b.grid(16,9,[=](float u,float v){
 float y=.051f+.078f*j+.017f*sinf((v-.5f)*PI);
 float z=(2*u-1)*w+.281f*(y-.053f);
 return V{1.987f-.124f*z*z-.151f*sq(y-.053f)-.014f*powf(abs(2*u-1),8.f),y,z-.267f};});
 }
 b.end();
 }
 void draw(Batch&b,T h,float open){
 b.put(skin,h,Paint::Head,white,open);
 for(float side:{-1.f,1.f}){
 T t=h*sc({side,1,1});
 b.put(plate,t,Silver,{.838f,.869f,.931f});
 b.put(inset,t,Black);
 b.put(rim,t,Metal,{.197f,.134f,.119f});
 b.put(glass,t,Eye,white,2);
 }}
};
}
