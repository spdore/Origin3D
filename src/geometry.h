#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <string>
#include <map>
#include <stdexcept>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <functional>
#include <numeric>
using namespace std;
constexpr float PI=3.14159265359f,rad=PI/180;
float sat(float x){return clamp(x,0.f,1.f);}
float ramp(float a,float b,float v){return sat((v-a)/(b-a));}
float smooth(float t){return t*t*(3-2*t);}
float s(float a,float b,float v){return smooth(ramp(a,b,v));}
float mix(float a,float b,float t){return a+t*(b-a);}
float bell(float x){return expf(-x*x);}
float noise(unsigned i){i^=i>>16;i*=0x7feb352du;i^=i>>15;i*=0x846ca68bu;i^=i>>16;return (i&0xffff)/65535.f;}
struct V{
 float x=0,y=0,z=0;
 V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
 V operator*(float v)const{return {x*v,y*v,z*v};}
 V operator/(float v)const{return *this*(1/v);}
 V operator-()const{return {-x,-y,-z};}
};
V operator*(float k,V v){return v*k;}
V mix(V a,V b,float t){return a+(b-a)*t;}
V mul(V a,V b){return {a.x*b.x,a.y*b.y,a.z*b.z};}
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float len(V v){return sqrtf(dot(v,v));}
V unit(V v){return v/max(1e-8f,len(v));}
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1},white{1,1,1};
struct T{
 V x=X,y=Y,z=Z,o={};
 V rot(V v)const{return v.x*x+v.y*y+v.z*z;}
 V unrot(V v)const{return {dot(x,v),dot(y,v),dot(z,v)};}
 V operator()(V v)const{return o+rot(v);}
 T operator*(T b)const{return {rot(b.x),rot(b.y),rot(b.z),(*this)(b.o)};}
};
T tr(V p){return {X,Y,Z,p};}
T sc(V v){return {X*v.x,Y*v.y,Z*v.z,{}};}
T scale(float v){return sc({v,v,v});}
T rx(float a){float c=cosf(a*rad),s=sinf(a*rad);return {X,{0,c,s},{0,-s,c},{}};}
T ry(float a){float c=cosf(a*rad),s=sinf(a*rad);return {{c,0,-s},Y,{s,0,c},{}};}
T rz(float a){float c=cosf(a*rad),s=sinf(a*rad);return {{c,s,0},{-s,c,0},Z,{}};}
T axis(V p,V q,V front=Z){
 V up=unit(q-p);if(fabsf(dot(up,front))>.965f)front=X;
 V right=unit(cross(up,front));return {right,up,cross(right,up),p};
}
struct Key{float t;V v;};
V path(float t,initializer_list<Key> k){
 const Key*a=k.begin();int n=(int)k.size();
 if(t<=a[0].t)return a[0].v;
 for(int j=1;j<n;j++)if(t<=a[j].t){
 auto&p=a[j-1];auto&q=a[j];auto&p0=a[max(0,j-2)];auto&q1=a[min(n-1,j+1)];
 float h=q.t-p.t,r=(t-p.t)/h;
 V m0=(q.v-p0.v)*(h/(q.t-p0.t)),m1=(q1.v-p.v)*(h/(q1.t-p.t));
 return mix(p.v,q.v,smooth(r))+(m0*(1-r)-m1*r)*(r*(1-r));
 }return a[n-1].v;
}
struct Vertex{V p,n;float u,v;};
struct Shape{unsigned first,count;string name;bool animated=false;};
struct Row{V a;float w;};
struct Instance{Row x,y,z,o,tint;};
enum Paint{Plain,Silver,Scarlet,Body,UpperArm,Thigh,Eye,Timer,Black,Maw,Hide,Teeth,Ember,Rock,Glass,Concrete,Street,Stripe,Sign,Bark,Leaves,Skin,Fabric,Car,Water,Flash,Line,Head,Roof,Face,Claw,Back,Wall,Window,Train,Can,Dog,Pupil,Metal,Shadow,Light,Panel,Ground,Debris,ArmSurface,LegSurface,Lip,Horn,Hair,Neck,Crystal,Curtain,SignPaint,Alloy,Display,OfficeFront,Paver,Stone,SodaLabel,Alum,CastBase,AtriumGlass,Enamel};
struct Batch{
 vector<Vertex> vertices;vector<unsigned>indices;vector<Shape>shapes;vector<vector<Instance>> items;
 // Optional per-draw ownership for collision queries. Keep the GPU instance
 // layout unchanged, including when actors and props share a primitive.
 enum class Actor {none,hero,beast,building,street};
 struct Solid{Actor actor;int shape,instance;const char*group;};
 vector<Solid> solids;
 bool captureSolids=false,captureBuildings=false,captureStreet=false;
 Actor owner=Actor::none;
 const char*group="";
 struct ActorScope{
 Batch&b;Actor saved;const char*previous;
 ActorScope(Batch&b,Actor who,const char*name=""):b(b),saved(b.owner),previous(b.group){
 bool enabled=(who!=Actor::building||b.captureBuildings)&&(who!=Actor::street||b.captureStreet);
 b.owner=b.captureSolids&&enabled?who:Actor::none;
 b.group=name;}
 ActorScope(const ActorScope&)=delete;
 ActorScope&operator=(const ActorScope&)=delete;
 void part(const char*name){b.group=name;}
 ~ActorScope(){b.owner=saved;b.group=previous;}
 };
 int liveStart=0,liveEnd=0;
 int ball,pebble,box,cylinder,spike,torus,block,ragged,cone,dome,shard,glass,plume;
 int start(string name){int i=(int)shapes.size();shapes.push_back({(unsigned)indices.size(),0,name});items.emplace_back();return i;}
 void end(){
 auto&s=shapes.back();s.count=(unsigned)indices.size()-s.first;
 if(!s.count)return;
 vector<V>fallback;unsigned lo=*min_element(indices.begin()+s.first,indices.end());
 bool bad=false;
 for(unsigned i=lo;i<vertices.size();i++)if(!(dot(vertices[i].n,vertices[i].n)>.995f)){bad=true;break;}
 if(!bad)return;
 fallback.resize(vertices.size()-lo);
 for(unsigned i=s.first;i<indices.size();i+=3){
 auto a=indices[i],b=indices[i+1],c=indices[i+2];
 V n=cross(vertices[b].p-vertices[a].p,vertices[c].p-vertices[a].p);
 for(auto k:{a,b,c})fallback[k-lo]=fallback[k-lo]+n;}
 for(unsigned i=lo;i<vertices.size();i++){
 V& n=vertices[i].n;if(dot(n,n)>.995f)continue;
 if(dot(n,n)>.00001f){n=unit(n);continue;}
 V candidate=unit(fallback[i-lo]);n=len(candidate)>.0001f?unit(candidate):Y;}
 }
 int drum(string name,int sides,float bottom,float top){
 int id=start(name);
 grid(sides,1,[=](float u,float v){
 float a=(u-.5f)*2*PI;return V{sinf(a),mix(bottom,top,v),cosf(a)};},true);
 for(int j:{0,1}){
 unsigned center=unsigned(vertices.size());float y=j==0?bottom:top;
 V n=j==0?-Y:Y;vertices.push_back({Y*y,n,.5f,.5f});
 for(int i=0;i<=sides;i++){
 float a=(float(i)/sides-.5f)*2*PI;
 V p={sinf(a),y,cosf(a)};
 vertices.push_back({p,n,.5f+.5f*p.x,.5f+.5f*p.z});
 if(i){unsigned prev=center+i;indices.insert(indices.end(),{center,prev+unsigned(1-j),prev+unsigned(j)});}}}
 end();return id;
 }
 template<class F>void grid(int u,int v,F fn,bool wrap=false){
 unsigned base=(unsigned)vertices.size();
 for(int y=0;y<=v;y++)for(int x=0;x<=u;x++){
 float a=float(x)/u,b=float(y)/v,eps=.001f;
 auto val=[&](float i,float j){return fn(wrap?i:sat(i),sat(j));};
 float bb=clamp(b,.001f,.999f);
 V p=val(a,b);V du=val(a+eps,bb)-val(a-eps,bb);V dv=val(a,bb+eps)-val(a,bb-eps);
 V n=unit(cross(du,dv));vertices.push_back({p,n,a,b});
 if(x<u&&y<v){unsigned k=base+y*(u+1)+x,r=k+u+1;indices.insert(indices.end(),{k,k+1,r,r,k+1,r+1});}
 }}
 template<class F>int lathe(string name,int slices,int rings,F fn){
 int id=start(name);grid(slices,rings,[=](float x,float y){float a=(x-.5f)*2*PI;return fn(sinf(a),cosf(a),y);},true);end();return id;}
 template<class F>int ellipsoid(string name,int slices,int rings,F deform){
 return lathe(name,slices,rings,[=](float x,float z,float v){float y=sinf((v-.5f)*PI),r=cosf((v-.5f)*PI);return deform(V{x*r,y,z*r});});}
 int loft(string name,int sides,initializer_list<Key> keys,int n=40){
 return lathe(name,sides,n,[&](float x,float z,float y){auto q=path(y,keys);return V{q.x*x,y,q.y*z+q.z};});}
 void put(int shape,T t,int mat,V color=white,float seed=0){
 if(owner!=Actor::none&&shape!=plume)solids.push_back({owner,shape,int(items[shape].size()),group});
 items[shape].push_back({{t.x,1/max(dot(t.x,t.x),1e-10f)},{t.y,1/max(dot(t.y,t.y),1e-10f)},{t.z,1/max(dot(t.z,t.z),1e-10f)},{t.o,(float)mat},{color,seed}});
 }
 void oval(T b,V p,V size,int mat,V color=white,float seed=0){put(ball,b*tr(p)*sc(size),mat,color,seed);}
 void blob(T b,V p,V size,int mat,V color=white,float seed=0){put(pebble,b*tr(p)*sc(size),mat,color,seed);}
 void cube(T b,V p,V full,int mat,V color=white,float seed=0){put(box,b*tr(p)*sc(full*.5f),mat,color,seed);}
 void rod(T b,V a,V c,float r,int mat,V col=white,float extra=0){put(cylinder,b*axis(a,c)*sc({r,len(c-a),r}),mat,col,extra);}
 void limb(T b,V a,V c,float r,float d,int mat,V col=white){put(ball,b*axis(a,c)*tr(Y*(len(c-a)*.5f))*sc({r,len(c-a)*.58f,d}),mat,col);}
 void thorn(T b,V a,V c,float r,int mat,V col=white){put(spike,b*axis(a,c)*sc({r,len(c-a),r}),mat,col);}
 struct Joint{float u;V center;float r,d;};
 struct Section{int shape,base,n,m,circle,offset=-1;};
 vector<float> relief;
 static float axial(int region,float angle,float v){
 float x=sinf(angle),z=cosf(angle),y=v;
 auto peak=[](float q){return bell(q);};
 if(region==0){
 float knuckles=bell((v-.421f)/.024f)+.773f*bell((v-.676f)/.023f);
 float joint=bell((v-.48f-.01f*x)/.013f)+bell((v-.725f-.012f*x)/.014f);
 return 1+.029f*knuckles*(1-.54f*z)-.032f*joint*s(-.18f,.7f,z)-.019f*bell((v-.815f)/.128f)*x*x;}
 if(region==1){
 // Triceps long head, biceps, brachioradialis and wrist extensors.
 float cap=.113f*bell((v-.173f)/.103f)*bell((z-.432f)/.571f);
 float bicep=.109f*s(-.252f,.837f,z)*bell((v-.34f)/.113f);
 float tendon=-.054f*bell((z-.174f)/.181f)*bell((v-.361f)/.091f);
 float triceps=.071f*bell((v-.29f+.031f*x)/.106f)*s(.077f,-.838f,z);
 float olecranon=.179f*bell((v-.538f)/.048f)*s(.23f,-.94f,z);
 float ulnar=-.054f*bell((v-.531f+.021f*x)/.024f)*s(-.21f,.968f,z);
 float ext=.092f*bell((v-.674f)/.128f)*bell((x+.371f-1.72f*(v-.69f))/.5f);
 float radius=.079f*bell((v-.715f)/.167f)*bell((x-.721f)/.353f);
 float lower=.021f*bell((v-.831f)/.124f)*cosf(6*angle+v*8.36f);
 return (1+cap+bicep+tendon+triceps+olecranon+ulnar+ext+radius+lower)*(1-.127f*bell((v-.358f)/.219f));}
 float vastus=bell((v-.247f)/.159f)*(.067f*bell((x-.723f)/.297f)-.042f*bell((x-.433f)/.179f)+.073f*bell((x+.241f)/.44f));
 float front=bell((v-.408f)/.081f)*.111f*bell((x+.418f)/.336f);
 float calf=.112f*bell((v-.682f)/.088f)*bell((abs(x)-.733f)/.312f);
 float shin=.086f*bell((x-.19f)/.165f)*bell((v-.724f)/.164f)*s(.574f,.84f,z);
 return 1+vastus+front+calf+shin;
 }
 void sculpt(Section&mesh,int region){
 mesh.offset=int(relief.size());
 for(int y=0;y<=mesh.m;y++)for(int x=0;x<=mesh.n;x++)relief.push_back(axial(region,2*PI*(float(x)/mesh.n-.5f),float(y)/mesh.m));
 }
 vector<array<float,2>> directions;
 Section flexible(string name,int n,int m){
 int base=int(vertices.size());if(!liveStart)liveStart=base;
 int shape=lathe(name,n,m,[](float x,float z,float v){return V{x,v,z};});
 shapes[shape].animated=true;liveEnd=int(vertices.size());
  int ring=int(directions.size());
 for(int k=0;k<=n;k++){
 float t=(float(k)/n-.5f)*2*PI;directions.push_back({sinf(t),cosf(t)});}
 return {shape,base,n,m,ring};}
 void deform(Section mesh,T frame,initializer_list<Joint> profile,int mat,V front=Z,V color=white,float seed=0){
 const int n=mesh.n,m=mesh.m,base=mesh.base;
 auto j=profile.begin(),end=profile.end();int count=int(profile.size());
 V right{},lastCenter{};float radius0=0;
 for(int i=0,k=0;i<=m;i++){
 float v=float(i)/m;
 while(k<count-2&&v>j[k+1].u)k++;
 auto&a=j[k];auto&b=j[k+1];auto&c=j[max(0,k-1)];auto&d=j[min(count-1,k+2)];
 float span=b.u-a.u;
 float t=sat((v-a.u)/span);
 V m0=(b.center-c.center)*(span/(b.u-c.u)),m1=(d.center-a.center)*(span/(d.u-a.u));
 V center=mix(a.center,b.center,smooth(t))+m0*(t*(1-t)*(1-t))-m1*(t*t*(1-t));
 V up=unit((b.center-a.center)*(6*t*(1-t))+m0*(1-4*t+3*t*t)+m1*(3*t*t-2*t));
 if(dot(up,up)<.3f)up=unit(b.center-a.center);
 // Smooth the ring's normal through a hinge, independently of its centre.
 // A local derivative flips the inside of a bent elbow or knee.
 if(mesh.offset>=0&&v>.242f&&v<.832f){
 bool arm=m==76;
 int pivot=arm?7:6;
 V origin=j[pivot].center;
 V u=unit(origin-j[3].center),w=unit(j[arm?10:9].center-origin);
 float angle=acosf(clamp(dot(u,w),-.999f,.999f));
 float joint=s(1.35f,2.34f,angle);
 float span=(arm?.154f:.169f)+joint*.082f;
 float h=s(j[pivot].u-span,j[pivot].u+span,v);
 V axis=unit(mix(u,w,h));
 if(joint>0)axis=unit(mix(axis,unit(u*sinf(angle*(1-h))+w*sinf(angle*h)),joint));float weight=s(.242f,.376f,v)*s(.832f,.691f,v);
 up=unit(mix(up,axis,weight));}
 if(i==0)right=unit(cross(up,abs(dot(front,up))>.935f?X:front));
 else right=unit(right-up*dot(up,right));
 if(dot(right,right)<.2f)right=unit(cross(up,abs(up.z)>.98f?X:Z));
 V fwd=cross(right,up);
 auto interp=[&](float Joint::* r){
 float l=(b.*r-c.*r)*span/(b.u-c.u),q=(d.*r-a.*r)*span/(d.u-a.u);
 return mix(a.*r,b.*r,smooth(t))+t*(1-t)*((1-t)*l-t*q);};
 float r=max(.0002f,interp(&Joint::r)),depth=max(.0002f,interp(&Joint::d));
 for(int q=0;q<=n;q++){
 auto&pt=vertices[base+i*(n+1)+q];
 const auto& dir=directions[mesh.circle+q];
 float offset=mesh.offset<0?1.f:relief[mesh.offset+i*(n+1)+q];
 pt.p=center+right*(dir[0]*r*offset)+fwd*(dir[1]*depth*offset);}
 }
 for(int i=0;i<=m;i++)for(int q=0;q<=n;q++){
 int at=base+i*(n+1)+q;
 int left=at+(q==0?n-1:-1),right=at+(q==n?1-n:1);
 auto&vertex=vertices[at];V a=vertices[right].p-vertices[left].p;
 V c=vertices[i==m?at:at+n+1].p-vertices[i==0?at:at-n-1].p;
 vertex.n=unit(cross(a,c));if(len(vertex.n)<.5f)vertex.n=Y;}
 put(mesh.shape,frame,mat,color,seed);}
 void reset(){for(auto&l:items)l.clear();solids.clear();}
 Batch(){
 ball=ellipsoid("polished",24,16,[](V a){return a;});
 pebble=ellipsoid("round",9,7,[](V a){return a;});
 plume=start("volumetric sprite");grid(1,1,[](float x,float y){return V{2*x-1,2*y-1,0};});end();
 box=start("box");
 for(T b:{T{},ry(90),ry(180),ry(-90),rx(-90),rx(90)})grid(1,1,[&](float x,float y){return b({2*x-1,2*y-1,1});});
 end();
 cylinder=drum("tube",12,0,1);
 spike=lathe("barb",11,8,[](float x,float z,float y){float r=powf(max(0.f,1-y),.77f);return V{x*r,y,z*r+.32f*y*y};});
 torus=start("ring");grid(36,10,[](float a,float b){a=a*2*PI;b=b*2*PI;float r=1+.09f*cosf(b);return V{cosf(a)*r,sinf(a)*r,.09f*sinf(b)};},true);end();
 ragged=ellipsoid("basalt",14,10,[](V p){return p*(1+.19f*sinf(p.x*5+p.z*2)*sinf(p.y*6+p.x*3)+.075f*cosf(p.z*11+p.y*8));});
 shard=ellipsoid("fragment",5,3,[](V p){return p*(1+.22f*sinf(6*p.x+9*p.y+8*p.z));});
 block=drum("curved facade",64,-1,1);
 }
};
struct Camera{
 V eye={0,22,70},target={0,20,0};float fov=42,roll=0;float shiftX=0,shiftY=0;
 V forward()const{return unit(target-eye);}
 V right()const{V d=forward();V r=unit(cross(d,Y));return r*cosf(roll*rad)+cross(r,d)*sinf(roll*rad);}
 V up()const{return cross(right(),forward());}
 V project(V p)const{V a=p-eye;float z=dot(a,forward());float k=1/(2*tanf(fov*.5f*rad)*max(.01f,z));return {.5f+shiftX+dot(a,right())*k*.5625f,.5f+shiftY-dot(a,up())*k,z};}
 V ray(float u,float v)const{
 float k=2*tanf(.5f*fov*rad);return unit(forward()+right()*((u-.5f-shiftX)*k/.5625f)-up()*((v-.5f-shiftY)*k));}
 V solveWrist(V shoulder,V key)const{
 V r=ray(key.x,key.y);V v=shoulder-eye;float t=dot(v,r);float d=sqrtf(max(0.f,key.z*key.z-dot(v,v)+t*t));
 return eye+r*max(2.f,t-d);}
 void align(V p,float x,float y,float limit=.45f){V q=project(p);shiftX+=clamp(x-q.x,-limit,limit);shiftY+=clamp(y-q.y,-limit,limit);}
};
struct LightState{
 V sun={.55f,.78f,-.37f},focus={0,20,0},lamp={0,30,0};float exposure=1,fog=.0038f,cloud=0,energy=0,shadowRadius=65,fade=1;int card=0;float distance=0,aperture=0; V spark{};float lensGlare=0;bool calibrated=true;
 Row blockers[24]{};int blockCount=0;
 void sphere(V p,float radius){if(blockCount<24)blockers[blockCount++]={p,radius};}
};
