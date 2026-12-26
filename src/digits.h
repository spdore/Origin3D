#pragma once
#include "geometry.h"
// A sparse observation of the five terminal pads on the reaching hand.
// Coordinates are in a 352 x 198 observation plane. Knuckles are solved in 3D.
struct Fingers {
 struct Target{ float frame; V pad[5]; };
 static V target(float f,int j){
 static constexpr Target refs[]={
 {2096,{{30,29},{12,-3},{-7,-6},{-23,9},{-26,27}}},
 {2105,{{48,27},{23,-7},{1,-5},{-9,6},{-13,27}}},
 {2110,{{64,31},{35,-14},{11,-11},{-6,1},{-7,24}}},
 {2117,{{83,37},{48,-23},{20,-19},{-2,3},{-2,31}}},
 {2124,{{99,51},{64,-43},{32,-38},{7,17},{1,47}}},
 {2128,{{104,60},{79,-49},{46,-40},{14,24},{3,59}}},
 {2133,{{112,71},{95,-39},{50,-27},{22,34},{7,68}}},
 {2138,{{117,81},{103,-22},{54,-14},{29,40},{10,78}}},
 {2143,{{118,92},{102,6},{57,12},{31,58},{13,94}}},
 {2147,{{116,100},{100,19},{61,21},{33,62},{15,104}}},
 {2151,{{115,107},{98,31},{60,34},{32,74},{14,114}}},
 {2158,{{113,116},{95,47},{57,50},{33,89},{15,128}}},
 {2163,{{112,124},{95,56},{58,62},{32,101},{16,142}}},
 {2171,{{115,134},{97,67},{60,78},{34,114},{20,152}}},
 {2175,{{116,137},{99,73},{63,84},{36,120},{22,157}}},
 {2180,{{119,139},{101,76},{66,90},{38,126},{24,161}}},
 {2190,{{124,141},{110,80},{75,95},{47,130},{36,166}}},
 {2200,{{132,143},{121,81},{88,97},{61,131},{46,165}}},
 {2209,{{141,139},{131,78},{102,98},{75,132},{59,161}}}};
 int i=0,n=int(size(refs));while(i<n-2&&f>refs[i+1].frame)i++;
 auto a=refs[max(0,i-1)],b=refs[i],c=refs[i+1],d=refs[min(n-1,i+2)];
 float t=ramp(b.frame,c.frame,f),h=c.frame-b.frame;
 V m0=(c.pad[j]-a.pad[j])*(h/(c.frame-a.frame));
 V m1=(d.pad[j]-b.pad[j])*(h/(d.frame-b.frame));
 return mix(b.pad[j],c.pad[j],smooth(t))+(m0*(1-t)-m1*t)*(t*(1-t));
 }
 struct Chain{V a,c,d,e;};
 using Angles=array<float,4>;
 static Chain chain(int j,float side,Angles p,float reach,float cup=0){
 float pos=(j-2.5f)*side;
 float size=j==0?1.027f:j==4?.738f:j==2?1.034f:.969f;
 float opposition=j==0?-side*9.f:(j==4?3.f:j==3?1.5f:pos*4.72f)*reach;
 float hollow=cup*(j==4?1.f:j==3?.351f:0.f);
 T finger=tr({j==0?-side*1.438f:pos*.655f+side*.091f*hollow,j==0?.739f:(j==4?1.303f:j==3?1.719f:1.917f)-.164f*hollow,j==0?.094f:.138f*hollow})*rz(p[0])*ry(opposition);
 V a=finger.o;finger=finger*rx(p[1]);
 V c=finger({0,1.045f*size,0});finger=finger*tr({0,1.045f*size,0})*ry(-side*(j==4?19.f:j==3?13.f:j==0?-16.f:0.f)*reach)*rx(p[2]);
 V d=finger({0,.806f*size,0});finger=finger*tr({0,.806f*size,0})*rx(p[3]);
 return {a,c,d,finger({0,.638f*size,0})};
 }
 struct CameraGuide{Camera cam;float frame=0;};
 // Two more anatomical observations per finger resolve foreshortening
 // ambiguities in a fit that otherwise only sees the five finger pads.
 // Each pair is (MCP root, PIP, DIP), in the 960x540 review plane.
 struct Observation {float t;Chain p[5];};
 static Chain observation(float f,int j){
 static constexpr Observation keys[]={
 {2130,{{{119,201},{188,187},{249,183}},{{185,121},{204,45},{229,-32}},{{124,108},{127,25},{135,-58}},{{66,134},{44,65},{48,61}},{{32,171},{-18,147},{-15,159}}}},
 {2141,{{{124,258},{208,249},{257,243}},{{185,171},{207,89},{242,29}},{{127,165},{137,73},{143,10}},{{63,205},{55,111},{71,105}},{{22,237},{-12,199},{-11,221}}}},
 {2148,{{{133,301},{204,281},{263,280}},{{191,214},{220,138},{249,92}},{{143,216},{148,120},{159,71}},{{74,251},{69,198},{78,178}},{{40,284},{-3,283},{19,280}}}},
 {2158,{{{132,355},{213,342},{263,333}},{{189,275},{208,210},{243,151}},{{137,274},{130,190},{138,143}},{{71,306},{52,259},{64,242}},{{29,353},{-8,345},{13,352}}}},
 {2175,{{{137,410},{210,385},{262,378}},{{191,314},{215,252},{241,218}},{{130,319},{129,255},{148,224}},{{72,352},{49,314},{72,315}},{{40,403},{15,390},{42,410}}}},
 {2186,{{{156,413},{228,389},{278,386}},{{209,323},{235,267},{261,234}},{{149,332},{144,267},{161,240}},{{94,365},{73,314},{99,326}},{{68,404},{35,397},{62,423}}}},
 {2198,{{{179,418},{248,391},{309,389}},{{223,330},{250,266},{286,240}},{{169,331},{174,269},{200,247}},{{126,367},{110,314},{146,331}},{{95,407},{73,392},{104,427}}}},
 {2209,{{{208,405},{268,369},{326,370}},{{253,309},{282,245},{321,216}},{{197,323},{206,244},{239,229}},{{153,349},{143,291},{181,310}},{{125,385},{103,378},{150,411}}}}};
 V t=target(f,j)*(960.f/352);
 auto value=[&](V Chain::*member){
 int n=0;while(n<int(size(keys))-2&&f>keys[n+1].t)n++;
 auto&a=keys[max(0,n-1)],&b=keys[n],&c=keys[n+1],&d=keys[min(int(size(keys))-1,n+2)];
 float h=c.t-b.t,u=ramp(b.t,c.t,f);
 V left=(c.p[j].*member-a.p[j].*member)*(h/(c.t-a.t)),right=(d.p[j].*member-b.p[j].*member)*(h/(d.t-b.t));
 return mix(b.p[j].*member,c.p[j].*member,smooth(u))+(left*(1-u)-right*u)*(u*(1-u));};
 return {value(&Chain::a),value(&Chain::c),value(&Chain::d),t};}
 static Chain refine(const CameraGuide&guide,T hand,int j,Chain rest){
 float f=guide.frame;
 if(f<2115)return rest;
 Chain target=observation(f,j);V obs[4]={target.a,target.c,target.d,target.e};
 V initial[4]={rest.a,rest.c,rest.d,rest.e},ray[4],points[4],goal[4],relative=guide.cam.eye-hand.o;
 auto unrotate=[&](V p){return hand.unrot(p)/dot(hand.x,hand.x);};
 V eye=unrotate(relative);
 float lengths[]={len(rest.c-rest.a),len(rest.d-rest.c),len(rest.e-rest.d)};
 for(int i=0;i<4;i++){
 ray[i]=unit(unrotate(guide.cam.ray(obs[i].x/960.f,obs[i].y/540.f)));
 V d=initial[i]-eye;
 goal[i]=eye+ray[i]*dot(d,ray[i]);points[i]=goal[i];
 }
 // Preserve the web at the base of the phalanx and solve for depth, with a
 // soft prior on each bone from the unconstrained anatomical pose.
 points[0]=mix(initial[0],goal[0],j==0?.075f:j==4?.086f:j==3?.144f:.217f);
 if(j>0) points[0].x=mix(initial[0].x,points[0].x,.19f);
 points[0].z=clamp(points[0].z,-.126f,.616f);
 for(int pass=0;pass<19;pass++){
 for(int i=1;i<4;i++){
 V a=points[i]-eye;
 V delta=ray[i]*dot(a,ray[i])-a;
 points[i]=points[i]+delta*(i==3?.594f:.316f)+(goal[i]-points[i])*.032f;
 }
 for(int sweep=0;sweep<2;sweep++)for(int k=0;k<3;k++){
 int i=sweep?2-k:k;
 V d=points[i+1]-points[i];
 V correction=unit(d)*(len(d)-lengths[i]);
 points[i+1]=points[i+1]-correction*(i==0?.986f:.532f);
 if(i!=0)points[i]=points[i]+correction*.457f;
 }
 }
 float blend=s(2115,2138,f)*(j==0?.132f:j>=3?.184f:.556f);
 for(int i=0;i<4;i++)points[i]=mix(initial[i],points[i],blend);
 return {points[0],points[1],points[2],points[3]};
 }
 static float radius(int j){return j==0?.363f:j==4?.332f:j==1?.342f:j==3?.372f:.372f;}
 static void knuckles(Chain* hand,float side){
 // The metacarpal fan is constrained at the first joint, before solving
 // the remaining pad distances. Fanning out the base prevents crossed webs.
 V dx=X*(-side);
 auto move=[](Chain&c,V v){c.c=c.c+v;c.d=c.d+v;c.e=c.e+v;};
 for(int pass=0;pass<5;pass++)for(int i=1;i<4;i++){
 Chain&u=hand[i],&v=hand[i+1];
 float shift=(radius(i)+radius(i+1)+.093f-dot(dx,u.c-v.c))*.5f;
 if(shift>0){move(u,dx*shift);move(v,-shift*dx);}}
 }
 static float separate(Chain*hand){
 float worst=0;
 for(int i=0;i<5;i++)for(int j=i+1;j<5;j++){
 auto at=[](Chain&c,int i)->V&{return i==0?c.a:i==1?c.c:i==2?c.d:c.e;};
 for(int m=0;m<3;m++)for(int n=0;n<3;n++){
 if(m+n==0)continue;
 V&a=at(hand[i],m),&b=at(hand[i],m+1),&c=at(hand[j],n),&d=at(hand[j],n+1);
 V u=b-a,v=d-c,r=a-c;
 float uu=dot(u,u),vv=dot(v,v),uv=dot(u,v),ur=dot(u,r),vr=dot(v,r);
 float s=sat((uv*vr-vv*ur)/max(1e-7f,uu*vv-uv*uv));
 float t=sat((uv*s+vr)/max(vv,.0001f));s=sat((uv*t-ur)/max(uu,.0001f));
 V gap=a+u*s-c-v*t;
 float width=radius(i)*(1.072f-.079f*(m+s))+radius(j)*(1.072f-.079f*(n+t));
 float diff=width-len(gap);
 if(diff<.0001f)continue;
 worst=max(worst,diff);
 float p=m?1-s:0,q=n?1-t:0;
 V move=unit(gap)*(.89f*diff/(.01f+p*p+q*q+s*s+t*t));
 a=a+move*p;b=b+move*s;c=c-move*q;d=d-move*t;
 }}
 return worst;
 }
 static Chain articulate(int j,float side,float curl,float reach,T palm,const CameraGuide&guide){
 float pos=(j-2.5f)*side;
 float spread=j==0?side*(45+7*reach):(-pos*(6+5*reach));
 float flex=j==0?curl*.37f:sat(curl+(j>=3?.591f*reach:j==2?.364f*reach:-.054f*reach));
 Angles base={spread,8+flex*47+4*sinf(j*4.f),9+flex*76,13+flex*53};
 float f=guide.frame;
 if(side>0||f<2096)return chain(j,side,base,reach);
 float weight=s(2096,2118,f);
 float clench=1-s(2099,2129,f);
 float relax=s(2142,2196,f);float cup=s(2153,2190,f);
 float bend=j==1?.489f*relax:j==2?.63f*relax:j==3?.613f+.202f*relax:.918f;
 bend=mix(bend,.92f,clench);
 Angles rest={-pos*(8.1f+3.1f*(1-relax)),3+50*bend,4+84*bend,11+55*bend};
 if(j==0)rest={-54+14*clench,13,8+19*clench,27+31*clench};
 if(j==4)rest={24+14*cup,41.f+22.f*relax,59,28-18*relax};
 if(j==3){rest[0]+=3.5f;rest[1]+=4*relax;rest[3]-=27*relax;}
 Angles angle=rest;
 V desired=target(f,j);
 auto pixel=[&](Angles a){
 V q=guide.cam.project(palm(chain(j,side,a,reach,cup).e));
 return V{q.x*352,q.y*198,0};};
 // Damped, weighted least squares in the 2D dual of the four joint angles.
 const Angles cost={j==0?13.f:11.5f,12.f,14.f,11.f};
 for(int pass=0;pass<6;pass++){
 V point=pixel(angle),error=desired-point;
 V J[4];
 float xx=6.25f,xy=0,yy=6.25f;
 for(int i=0;i<4;i++){
 Angles d=angle;d[i]+=.12f;
 V u=(pixel(d)-point)*(cost[i]/.12f);J[i]=u;
 xx+=u.x*u.x;xy+=u.x*u.y;yy+=u.y*u.y;
 error=error+u*((angle[i]-rest[i])/cost[i]);}
 float inv=1/(xx*yy-xy*xy+.000001f);
 V dual={(yy*error.x-xy*error.y)*inv,(xx*error.y-xy*error.x)*inv,0};
 for(int i=0;i<4;i++){
 float v=rest[i]+cost[i]*clamp(dot(J[i],dual),-2.23f,2.23f);
 if(i==1)v=clamp(v,-10.f,j==4?64.f:j==3?59.f:73.f);
 if(i==0&&j==0)v=clamp(v,-79.f,-51.f);
 if(i==0&&j>0)v=clamp(v,-18.f,j==4?32.f:20.f);
 if(i>1)v=clamp(v,0.f,i==2?77.f:67.f);
 angle[i]=mix(angle[i],v,.57f);}
 }
 for(int k=0;k<4;k++)angle[k]=mix(base[k],angle[k],weight);
 return chain(j,side,angle,reach,cup);
 }
};
