#pragma once
#include "geometry.h"
struct Effects{
 Batch&b;
 void puff(V p,float x,float y,float opacity,float seed,V color,int additive=0){
 if(opacity<=.0001f)return;
 b.put(b.plume,tr(p)*sc({x,y,opacity}),additive,color,seed);}
 void dust(float f,V pos,V size,int count,float opacity=1,int seed=33,V color={.172f,.167f,.161f}){
 if(opacity<.002f)return;
 for(int i=0;i<count;i++){
 int j=seed+7*i;
 float t=f*.015f+noise(j)*6.29f;
 V p=pos+mul(size,V{2*noise(j+1)-1+.24f*sinf(t),noise(j+2)+.15f*sinf(t*.65f),2*noise(j+3)-1+.31f*cosf(t*.53f)});
 float r=size.y*(.59f+noise(j+4)*1.38f);
 puff(p,r*1.24f,r,opacity*(.37f+.61f*noise(j+6)),noise(j+5),color*(.61f+noise(j+2)*.79f));}}
 void burst(float f,float start,V pos,V ext,float speed,int count,bool glass=false,float size=1){
 float t=(f-start)/24.f;if(t<0||t>6)return;
 for(int i=0;i<count;i++){
 int j=157+i*11;
 float dt=t-noise(j)*.38f;if(dt<0)continue;
 V p=pos+mul(ext,V{noise(j+1)*2-1,noise(j+2)*2-1,noise(j+3)*2-1});
 float a=2*PI*noise(j+4);float v=speed*(.12f+.86f*noise(j+5));
 V vel={v*cosf(a),v*(.42f+noise(j+6)),v*sinf(a)};
 p=p+vel*dt-Y*(.5f*12.15f*dt*dt);
 if(p.y<0)continue;
 float r=size*(.037f+.61f*powf(noise(j+7),3.f))*(glass?.54f:1.f);
 T spin=tr(p)*rx(noise(j+8)*600+t*noise(j+9)*630)*ry(noise(j+10)*400+t*364);
 b.put(glass?b.box:b.shard,spin*sc({r,r*(.29f+noise(j+2)),r*(glass?.054f:.72f)}),glass?Metal:Rock,glass?V{1.22f,1.45f,1.56f}:V{.34f,.33f,.31f});
 }}
 void arc(float f,V source,V goal,float energy){
 if(energy<.01f)return;
 for(int k=0;k<3;k++){
 V last=source;
 for(int j=1;j<=15;j++){
 float t=j/15.f;float phase=f*.78f+k*19+j*11.79f;
 V p=mix(source,goal,t)+V{sinf(phase),cosf(phase*1.39f),sinf(phase*.91f)}*(sin(t*PI)*.23f);
 b.rod(T{},last,p,.044f*energy,Flash,{.15f,1.45f,.63f});last=p;}}
 puff(source,6,5,energy*.254f,.31f,{.041f,.72f,.33f},1);
 puff(goal,4,3,energy*.32f,.71f,{.062f,1.f,.48f},1);}
 void sortPuffs(Camera& cam){
 auto&v=b.items[b.plume];auto forward=cam.forward();auto eye=cam.eye;
 v.erase(remove_if(v.begin(),v.end(),[&](const Instance&a){return dot(a.o.a-eye,forward)<.05f;}),v.end());
 sort(v.begin(),v.end(),[&](const Instance&a,const Instance&c){return dot(a.o.a,forward)>dot(c.o.a,forward);});}
};
