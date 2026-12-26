#pragma once
#include "geometry.h"
// The shape is specified in metres. Shoulder and neck meet on an
// identical 128-vertex loop, with a common UV and analytical normals.
// The cervical section deforms with the head without a rigid collar.
namespace torsoForm {
constexpr int sides=128,neckRings=46;
constexpr float cut=13.75f,top=18.772f;
inline V section(float h){
 return path(h,{{-.72f,{2.76f,2.16f,.118f}},
 {.592f,{3.116f,2.203f,.094f}},{1.626f,{3.226f,2.218f,.031f}},
 {3.858f,{2.917f,2.086f,-.028f}},{5.28f,{3.176f,2.281f,-.047f}},
 {6.829f,{3.604f,2.493f,-.064f}},{7.866f,{3.948f,2.611f,-.064f}},
 {8.81f,{4.337f,2.641f,-.036f}},{9.838f,{4.597f,2.773f,-.041f}},
 {10.716f,{4.725f,2.676f,-.006f}},
 {11.657f,{4.762f,2.405f,.021f}},{12.241f,{4.671f,2.252f,.002f}},
 {12.78f,{4.418f,2.09f,-.016f}},{13.241f,{3.624f,1.911f,-.026f}},
 {13.74f,{2.471f,1.634f,-.046f}},{14.383f,{1.697f,1.378f,-.079f}},
 {14.921f,{1.388f,1.244f,-.14f}},{15.973f,{1.219f,1.18f,-.193f}},
 {17.056f,{1.235f,1.223f,-.179f}},{17.757f,{1.213f,1.194f,-.111f}},
 {18.48f,{1.092f,1.127f,-.071f}},{18.772f,{.667f,.725f,.012f}}});
}
inline V surface(float theta,float h){
 V p=section(h);
 float a=sinf(theta),b=cosf(theta),u=abs(a),x=p.x*a,z=p.y*b+p.z,d=abs(x);
 float ventral=s(-.025f,.68f,b),dorsal=s(.021f,-.775f,b);
 float upper=h-10.44f-.321f*d+.105f*d*d;
 float epsilon=.032f*sin(1.4f*h+.33f*x);
 float crease=.103f*bell((d-.029f)/.153f)*bell((h-10.336f)/2.493f);
 float inner=s(.135f,1.123f,d);
 float pec=bell((d-2.073f)/1.694f)*bell(upper/1.467f);
 float outer=bell((d-3.531f)/.849f)*bell((h-10.96f)/1.42f);
 float sternum=bell(d/.73f)*bell((h-10.72f)/1.297f);
 float shelfY=h-8.792f+.209f*d-.068f*d*d;
 float shelf=(.303f*bell(shelfY/.279f)-.119f*bell((shelfY-.385f)/.413f))*s(.082f,1.242f,d)*s(4.57f,3.43f,d);
 float infraclavicular=.063f*bell((h-12.092f-.13f*d)/.36f)*bell((d-2.394f)/1.351f);
 float clavicle=.098f*bell((h-12.517f-.082f*d+.071f*cosf(1.534f*d))/.244f)*s(.081f,.99f,d)*s(4.781f,3.584f,d);
 float groove=.031f*bell((h-12.733f-.103f*d)/.147f)*bell((d-2.04f)/1.674f);
 z+=ventral*(.891f*pec*inner+.332f*outer+.285f*sternum-crease-shelf-infraclavicular+clavicle-groove);
 float linea=bell(d/.112f)*bell((h-5.658f)/2.97f);
 float pad=bell((d-.875f-.027f*h)/.855f);
 float belly=h-.169f*d+epsilon;
 float rectus=.245f*bell((belly-7.882f)/.691f)+.264f*bell((belly-6.31f)/.739f)+.223f*bell((belly-4.796f)/.734f)+.177f*bell((belly-3.064f)/1.167f);
 float arch=bell((d+.35f*(h-4.46f)-2.853f)/.21f)*bell((h-4.8f)/2.67f);
 float serratus=0;
 for(int i=0;i<4;i++){
 float t=h-8.711f+.76f*i-.757f*(d-2.77f)+.107f*(d-2.77f)*(d-2.77f);
 serratus+=.097f*bell(t/.344f)-.023f*bell((t-.338f)/.173f);}
 serratus*=bell((d-2.713f)/.746f);
 float oblique=bell((d-.211f*h-1.611f)/.365f)*bell((h-4.73f)/2.179f);
 z+=ventral*(pad*rectus-.061f*linea-.119f*arch+serratus+.166f*oblique);
 float lat=bell((u-.814f)/.193f)*bell((h-8.355f)/3.23f);
 float scapula=bell((d-2.319f)/1.265f)*bell((h-10.653f)/1.83f);
 float trapezius=bell((d-.814f+.133f*(h-10.31f))/.872f)*bell((h-11.416f)/2.9f);
 float spine=.23f*bell(d/.225f)*bell((h-9.69f)/5.47f);
 z-=dorsal*(.372f*scapula+.314f*trapezius+.337f*lat-spine);
 x+=a*(.209f*lat+.131f*oblique+.121f*serratus);
 // Two sternocleidomastoids insert behind the mandibular angle.  Offset
 // the two sides slightly to break the mathematical mirror symmetry.
 float tendonU=d-.315f-.236f*(h-13.02f)+.018f*a;
 float inNeck=bell((h-15.435f)/2.14f);
 float cords=(.131f*bell(tendonU/.174f)-.055f*bell((tendonU-.216f)/.134f))*inNeck;
 float tendon2=.066f*bell((d-.153f-.081f*(h-13.2f))/.091f)*inNeck;
 float windpipe=.118f*bell(d/.383f)*bell((h-15.278f)/.542f);
 float notch=.154f*bell(d/.451f)*bell((h-12.98f)/.368f);
 z+=ventral*(cords+tendon2+windpipe-notch);
 x+=a*(.046f*inNeck+.72f*cords);
 return {x,h,z};
}
inline Vertex sample(float a,float y){
 float th=(a-.5f)*2*PI;
 V point=surface(th,y);
 V du=surface(th+.0032f,y)-surface(th-.0032f,y);
 V dv=surface(th,y+.006f)-surface(th,y-.006f);
 return {point,unit(cross(du,dv)),a,y/14.7f};
}
struct Neck {
 Batch::Section mesh{};
 vector<Vertex> bind;array<float,neckRings+1> weight{};
 static constexpr int rings=96,radial=12,cY=81,loop=8*radial;
 array<Vertex,loop+1> root[2];
 int baseVertex[2][loop+1]{};
 array<Vertex,sides+1> waist{};
 static constexpr int cX(int j){return j?96:32;}
 int rigid(Batch&b){
 int start=int(b.vertices.size());
 int shape=b.start("torso | open glenoid fossae");
 for(int i=0;i<=rings;i++)for(int j=0;j<=sides;j++){
 int k=j>64;
 float dx=(j-cX(k))/float(radial),dy=(i-cY)/float(radial);
 float box=max(abs(dx),abs(dy));
 float circ=sqrtf(dx*dx+dy*dy);
 float w=s(2.119f,1.f,box)*s(float(rings),float(cY+radial),float(i));
 float shiftX=mix(dx,dx*(1.22f*box/max(.01f,circ)),w);
 float shiftY=mix(dy,dy*(box/max(.01f,circ)),w);
 float x=(cX(k)+shiftX*radial)/sides;
 float y=mix(-.72f,cut,(cY+shiftY*radial)/rings);
 if(i==rings)y=cut;
 b.vertices.push_back(sample(x,y));
 if(i==29)waist[j]=b.vertices.back();
 if(i<29||i>=rings||j>=sides)continue;
 if(abs(j+.5f-cX(k))<radial&&abs(i+.5f-cY)<radial)continue;
 unsigned a=start+i*(sides+1)+j,r=a+sides+1;
 b.indices.insert(b.indices.end(),{a,a+1,r,r,a+1,r+1});
 }
 b.end();
 for(int k=0;k<2;k++)for(int j=0;j<=loop;j++){
 // Walk all four sides exactly once; use equal perimeter steps.
 int oct=(j/radial)%8,rem=j%radial,r=radial;
 int xs[]={-r,-r,0,r,r,r,0,-r,-r},ys[]={0,-r,-r,-r,0,r,r,r,0};
 int side=k?-1:1;
 int ix=cX(k)+side*(xs[oct]+rem*((xs[oct+1]-xs[oct])/radial));
 int iy=cY+side*(ys[oct]+rem*((ys[oct+1]-ys[oct])/radial));
 int index=start+iy*(sides+1)+ix;
 root[k][j]=b.vertices[index];baseVertex[k][j]=index;
 }
 return shape;}
 static V frontAxis(float side,V a){
 V u=X*side,v=cross(u,a);
 if(dot(u,a)<-.94f)return unit(Z-a*dot(a,Z));
 return Z+cross(v,Z)+cross(v,cross(v,Z))/(1+dot(u,a));}
 void sew(Batch&b,Batch::Section limb,int which){
 // Bicubic sweep between the scapular opening and the first open ring
 // of the biceps. C0 at the boundary, with shared seam normals.
 constexpr int end=18,row=loop+1;
 if(limb.n!=loop)throw runtime_error("shoulder vertex correspondence");
 auto v=b.vertices.data()+limb.base;
 float side=which?1.f:-1.f;
 V shoulder={side*4.39f,11.72f,0};
 auto mid=[&](int i){return .25f*(v[i*row].p+v[i*row+24].p+v[i*row+48].p+v[i*row+72].p);};
 V u=unit(mid(23)-mid(17));
 float fold=s(.874f,-.339f,u.x*side);
 // With the arm held alongside the chest or in front of it, the scapula
 // rotates outward. Constrain the proximal biceps in the same direction.
 for(int i=end;i<32;i++){
 float t=s(32,16,float(i))*fold;
 for(int k=0;k<=loop;k++){
 auto&p=v[i*row+k].p;
 p.x+=side*(1.934f*t);}}
 for(int j=0;j<=loop;j++){
 Vertex a=root[which][j],z=v[end*row+j];
 V edge=z.p-a.p;
 float d=len(edge),side=which?1.f:-1.f;
 V normal=a.n;
 V tangent=unit(edge-normal*dot(normal,edge)+normal*(.21f*d+.34f*d*fold));
 V axis=unit(v[(end+1)*row+j].p-z.p);
 V c1=a.p+tangent*min(d*.347f,1.617f);
 V c2=z.p-unit(axis+unit(edge)*.386f)*min(d*.339f,.924f);
 float crest=.014f+.297f*s(-.37f,.803f,a.n.y+.231f)+.065f*abs(a.n.z);
 V bulge=unit(normal+z.n)*min(crest,.207f*d);
 v[j].p=a.p;v[j].n=a.n;
 for(int r=1;r<end;r++){
 float t=float(r)/end,k=1-t;
 v[r*row+j].p=a.p*(k*k*k)+3*t*k*(c1*k+c2*t)+z.p*(t*t*t)+bulge*(16*t*t*k*k);}
 }
 for(int i=1;i<=32;i++)for(int j=0;j<=loop;j++){
 int at=i*row+j;
 V du=v[at+(j==loop?1-loop:1)].p-v[at+(j==0?loop-1:-1)].p;
 V dv=v[at+row].p-v[at-row].p;
 V n=unit(cross(du,dv));
 if(dot(n,n)>.9f)v[at].n=n;}
 }
 void build(Batch&b){
 mesh=b.flexible("torso | cervical skin",sides,neckRings);
 bind.reserve((neckRings+1)*(sides+1));
 for(int i=0;i<=neckRings;i++){
 float h=i==0?cut:mix(cut,top,float(i)/neckRings);
 weight[i]=s(cut,18.621f,h);
 for(int j=0;j<=sides;j++){
 Vertex a=sample(float(j)/sides,h);bind.push_back(a);
 b.vertices[mesh.base+i*(sides+1)+j]=a;}}
 }
 void pose(Batch&b,T frame,T mask){
 V origin=frame.unrot(mask.o-frame.o);
 T turn{unit(frame.unrot(mask.x)),unit(frame.unrot(mask.y)),unit(frame.unrot(mask.z)),{}};
 T pivot=tr(origin)*turn*tr({0,-18.63f,-.32f});
 for(int i=0;i<=neckRings;i++){
 float w=weight[i];
 T k={mix(X,pivot.x,w),mix(Y,pivot.y,w),mix(Z,pivot.z,w),pivot.o*w};
 int begin=i*(sides+1);
 for(int j=0;j<=sides;j++)b.vertices[mesh.base+begin+j].p=k(bind[begin+j].p);
 }
 for(int i=1;i<=neckRings;i++)for(int j=0;j<=sides;j++){
 int id=mesh.base+i*(sides+1)+j;
 V du=b.vertices[id+(j==sides?1-sides:1)].p-b.vertices[id+(j==0?sides-1:-1)].p;
 V dv=b.vertices[id+(i==neckRings?0:sides+1)].p-b.vertices[id-sides-1].p;
 b.vertices[id].n=unit(cross(du,dv));}
 b.put(mesh.shape,frame,Body);
 }
};
}
