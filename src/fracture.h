#pragma once
#include "geometry.h"

// Voronoi fracture in the local plane of a pane. Cells are closed prisms.
// Each instance rotates around its own centroid once released.
struct Facade {
 struct Cell{int mesh;V center;};
 vector<Cell> cells;
 Batch& b;
 static vector<V> clip(const vector<V>&poly,V n,float h){
 vector<V> result;
 if(poly.empty())return result;
 V a=poly.back();float da=dot(a,n)-h;
 for(auto c:poly){
 float dc=dot(c,n)-h;
 if((da<=0)!=(dc<=0))result.push_back(mix(a,c,da/(da-dc)));
 if(dc<=0)result.push_back(c);
 a=c;da=dc;}
 return result;
 }
 Facade(Batch&batch):b(batch){
 const int count=26;
 V centers[count];
 for(int j=0;j<count;j++){
 float x=2*noise(113+27*j)-1,y=2*noise(69+47*j)-1;
 centers[j]={x*1.06f,y*1.545f,0};}
 for(int j=0;j<count;j++){
 vector<V> outline={{-1.06f,-1.545f,0},{1.06f,-1.545f,0},{1.06f,1.545f,0},{-1.06f,1.545f,0}};
 for(int k=0;k<count;k++)if(j!=k){
 V n=centers[k]-centers[j];float h=.5f*dot(n,centers[k]+centers[j]);
 outline=clip(outline,n,h);}
 if(outline.size()<3)throw runtime_error("empty glass fragment");
 V center=accumulate(outline.begin(),outline.end(),V{})/float(outline.size());
 cells.push_back({b.start("fractured glass facet"),center});
 float t=.0127f;
 for(int side:{-1,1}){
 unsigned v=unsigned(b.vertices.size());
 for(auto p:outline){
 V q=p-center+Z*(t*side);
 b.vertices.push_back({q,Z*float(side),p.x/2.12f+.5f,p.y/3.09f+.5f});}
 for(unsigned i=2;i<outline.size();i++){
 b.indices.push_back(v);b.indices.push_back(v+i-(side>0));b.indices.push_back(v+i-(side<0));}}
 for(size_t i=0;i<outline.size();i++){
 V a=outline[i]-center,c=outline[(i+1)%outline.size()]-center;
 b.grid(1,1,[&](float u,float v){return mix(a,c,u)+Z*(t*(2*v-1));});}
 b.end();}
 }
 void draw(float f,T wall){
 // Contact and stress wave travel outward from the shoulder.
 for(int u=-8;u<=8;u++)for(int v=0;v<22;v++){
 V p={2.12f*u,1.545f+3.09f*v,0};
 V d=p-V{-.2f,29.14f,0};float r=len(d);
 int k=8421+u*53+937*v;
 float due=3106.31f+r*.392f+noise(k)*.942f;
 float tear=r+.221f*d.x*sinf(1.7f*u)+noise(k)*2.67f;
 bool intact=f<due||tear>19.f;
 if(intact)b.cube(wall,p,{2.098f,3.07f,.039f},Curtain,{.17f,.31f,.293f},noise(k+1));
 else {
 T turn=wall*tr(p)*rz(((v+u)&1)*180.f);
 for(size_t j=0;j<cells.size();j++){
 auto&cell=cells[j];int id=k*41+int(j)*419;
 float stress=noise(id);
 float time=max(0.f,(f-due-1.714f*noise(id+1))/24.f);
 float fracture=s(18.6f,8,tear);
 bool detach=stress<fracture*.74f+.011f;
 if(tear<7)detach=true;
 float x=cell.center.x*((v+u)&1?-1:1),y=cell.center.y*((v+u)&1?-1:1);
 V dir=unit(V{d.x+x,d.y+y,0});
 float speed=(.51f+.89f*noise(id+2))*(5.46f+5.1f*fracture);
 T model;
 if(detach){
 V velocity=dir*(speed*.498f)+V{noise(id+3)*2.64f-1.32f,2.96f+6.8f*noise(id+4),(.31f+1.42f*noise(id+5))*speed};
 float effective=(1-expf(-.401f*time))/.401f;
 V offset=velocity*effective-Y*(.5f*11.15f*time*time);
 if(p.y+offset.y<0||time>2.58f+noise(id+8)*.643f)continue;
 float phase=effective*(122+472*noise(id+6));
 model=tr(wall.rot(offset))*turn*tr(cell.center)*ry(phase)*rx(phase*(noise(id+7)-.41f)*2.8f)*rz(phase*.421f);
 model=model*scale(mix(1, .157f+.651f*noise(id+11),s(0,.25f,time)));
 }else{
 float wobble=(1-expf(-16*time))*(.44f+fracture)*sin(9*time+noise(id+8)*5.87f);
 model=turn*tr(cell.center)*rx(13*wobble)*ry(24*wobble)*scale(.981f);}
 b.put(cell.mesh,model,Crystal,{.427f,.79f,.793f},noise(id+9));}}
 float collapse=s(due,due+9.3f+noise(k+11)*5.63f,f)*s(16,7,tear);
 if(!(collapse>.896f&&stressHole(k,tear))){
 V pos=p+V{-.16f*d.x*collapse,-collapse*collapse*2,1.71f*collapse+.051f};
 T frame=wall*tr(pos)*rz((noise(k+7)-.5f)*41*collapse)*ry(28*collapse)*rx(20*collapse);
 b.cube(frame,{-1.06f,0,0},{.094f,3.13f,.263f},Alloy,{.57f,.677f,.685f});
 b.cube(frame,{0,-1.545f,0},{2.153f,.123f,.288f},Alloy,{.61f,.741f,.695f});}
 }
 }
 static bool stressHole(int k,float t){return t<6||noise(k+13)>.42f;}
};
