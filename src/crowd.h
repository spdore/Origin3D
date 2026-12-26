#pragma once
#include "geometry.h"
struct Crowd{
 Batch&b;
 int head,hair,midHead,midHair,coat,jacket,trousers,sleeve,skirt,fineSleeve,shoe,human,rough,bag;
 static V profile(float x,float z,float t){
 V q=path(t,{{0,{.007f,.007f,.053f}},{.04f,{.029f,.027f,.042f}},{.115f,{.047f,.053f,.025f}},
 {.224f,{.057f,.073f,.011f}},{.357f,{.066f,.085f,.004f}},{.479f,{.071f,.09f,-.001f}},
 {.599f,{.074f,.097f,-.005f}},{.708f,{.073f,.096f,-.009f}},{.828f,{.064f,.084f,-.012f}},
 {.921f,{.049f,.062f,-.013f}},{.984f,{.022f,.027f,-.015f}},{1,{.0001f,.0001f,-.014f}}});
 float y=(t-.5f)*.229f;
 float cheek=bell((abs(x)-.633f)/.27f)*bell((t-.419f)/.12f);
 float socket=bell((abs(x)-.428f)/.267f)*bell((t-.514f)/.057f);
 float brow=bell((abs(x)-.422f)/.29f)*bell((t-.592f)/.053f);
 float bridge=bell(x/.13f)*bell((t-.456f)/.14f);
 float tip=bell(x/.178f)*bell((t-.387f)/.042f);
 float mouth=bell(x/.391f)*bell((t-.253f)/.078f);
 float chin=bell(x/.422f)*bell((t-.094f)/.064f);
 float detail=cheek*.0081f-socket*.0047f+.0054f*brow+.014f*bridge+.013f*tip+.0064f*mouth+.0059f*chin;
 return {q.x*x,y,q.z+q.y*z+s(.14f,.86f,z)*detail};
 }
 int locks,eyePatch,handShape,hood,hat;

 Crowd(Batch&b):b(b){
 head=b.lathe("facial profile",56,45,profile);
 midHead=b.lathe("pedestrian face",19,15,profile);
 auto hairLayer=[](float x,float z,float u){
 float h=.189f+.496f*s(-.39f,.82f,z)+.066f*s(.82f,1,z)-.142f*bell((abs(x)-.93f)/.061f)*s(0,.32f,z);
 h+=.027f*sinf(24*x+3*z)+.016f*cosf(47*z-8*x);
 float v=mix(h,1.f,u);
 V p=profile(x,z,v);
 float r=(.004f+.007f*bell((v-.775f)/.143f))*(1-s(.926f,1,v));
 return V{p.x+x*r,p.y+.012f*u,p.z+z*r};};
 hair=b.lathe("combed hair",44,25,hairLayer);midHair=b.lathe("pedestrian hair",16,9,hairLayer);
 locks=b.lathe("tapered hair lock",7,7,[](float x,float z,float t){
 float r=(.607f+.431f*s(0,.28f,t))*(1-s(.75f,1.f,t));
 return V{x*r+.19f*sinf(5*t),-t,z*r+.975f*sinf(t*2.15f)};});
 eyePatch=b.ellipsoid("eyelids",12,8,[](V p){return V{p.x,p.y*(1-.47f*p.x*p.x),p.z};});
 handShape=b.ellipsoid("hand",12,8,[](V p){return V{p.x,p.y,p.z*(.9f-.12f*p.y)};});
 hat=b.lathe("wool cap",32,14,[](float x,float z,float t){float r=(1+.033f*sinf(x*49+z*12))*sqrtf(max(0.f,1-powf(t,2.81f)));
 return V{x*r*.085f,t*.103f+.014f*z*r,z*r*.112f-.014f-.018f*t};});
 hood=b.loft("collar",14,{{0,{.163f,.121f}},{.3f,{.146f,.118f}},{1,{.105f,.101f}}},6);

 coat=b.loft("fitted coat",14,{{0,{.198f,.13f}},{.12f,{.183f,.118f}},{.38f,{.158f,.103f}},{.66f,{.192f,.128f}},{.85f,{.218f,.113f}},{.935f,{.172f,.093f}},{1,{.072f,.072f}}},12);
 jacket=b.loft("pedestrian coat",8,{{0,{.19f,.12f}},{.38f,{.16f,.102f}},{.84f,{.223f,.12f}},{1,{.072f,.072f}}},5);
 skirt=b.loft("pleated skirt",11,{{0,{.254f,.182f}},{.79f,{.198f,.128f}},{1,{.157f,.117f}}},6);
 auto taper=[](float x,float z,float y){float r=(y<.01f||y>.99f)?.12f:(1.16f-.39f*y);return V{x*r,y,z*r};};
 sleeve=b.lathe("sleeve",7,5,taper);fineSleeve=b.lathe("fabric folds",13,16,[](float x,float z,float y){
 float r=(y<.01f||y>.99f)?.14f:(1.079f-.297f*y+.026f*sinf(y*39+2*z));return V{x*r,y,z*r};});
 trousers=b.lathe("trouser",8,6,taper);
 shoe=b.ellipsoid("walking shoe",9,6,[](V p){return V{p.x*.062f,max(-.05f,p.y*.074f-.033f*p.z),p.z*.146f+.066f};});
 human=b.ellipsoid("distant head",7,5,[](V a){return a;});
 rough=b.lathe("distant limb",5,3,taper);
 bag=b.ellipsoid("bag",9,7,[](V p){return V{p.x*(1+.23f*abs(p.y)),p.y,p.z*(1+.23f*abs(p.y))};});
 }
 static V textile(int n){
 constexpr V c[]={{.023f,.031f,.039f},{.084f,.063f,.043f},{.03f,.042f,.063f},{.054f,.062f,.077f},{.156f,.119f,.094f},{.112f,.141f,.124f},{.082f,.095f,.134f},{.49f,.452f,.388f},{.207f,.206f,.195f},{.01f,.022f,.057f},{.248f,.019f,.046f},{.064f,.022f,.034f},{.017f,.024f,.044f},{.015f,.024f,.044f},{.59f,.594f,.624f},{.031f,.056f,.082f}};
 return c[abs(n)%16];}
 // id -1 and -2 are the pair by the station. Near limbs have a finer sleeve profile.
 void person(T root,int id,float phase,float gait,float look,float turn=0,int lod=1,float hug=0,float panic=0){
 bool woman=id==-2||id==-3||(id>=0&&noise(id*7+5)>.5f);
 float k=woman?.948f:1.f;
 float height=(.933f+noise(129+id)*.12f)*k;
 if(id<=-4)height=1;
 if(id==-1)height=1.047f;if(id==-2||id==-3)height=.966f;
 root=root*sc({k,height,k});
 V top=id==-1?V{.014f,.017f,.023f}:(id==-2||id==-3)?V{.426f,.387f,.332f}:textile(id*17+3);
 if(id==-4||id==-6||id==-7)top={.012f,.015f,.023f};
 if(id==-5)top={.118f,.157f,.051f};
 if(id==-8)top={.448f,.473f,.481f};
 if(id==-9)top={.021f,.039f,.056f};
 if(id==-10)top={.032f,.077f,.084f};
 V pants=textile(2*id%6),hairCol=woman&&id==-2?V{.047f,.029f,.018f}:V{.021f,.014f,.011f}*(.57f+noise(id+23)*2);
 V skin=white*(.624f+.356f*noise(id*19+3));
 V dark={.016f,.012f,.011f};
 float swing=cosf(phase)*gait,bob=powf(sinf(phase),2)*.033f*gait;
 float pelvis=.9f+bob-.11f*panic;
 auto link=[&](T base,V a,V c,float r,int m,V color,int shape){
 float L=len(c-a);b.put(shape,base*axis(a,c)*tr(-Y*r*.65f)*sc({r,L+r*1.31f,r}),m,color,noise(id));};
 T body=root*tr({0,pelvis,0})*rx(5+21*panic+2*abs(swing))*ry(-swing*8+turn*.16f)*rz(2.2f*swing);
 b.put(lod>1?coat:jacket,body*tr({0,-.092f,0})*sc({1,.718f,1}),Fabric,top,noise(id*17));
 if(woman&&(id%4==1||id==-3))b.put(skirt,body*tr({0,-.429f,0})*sc({1,.52f,1}),Fabric,pants);
 T face=body*tr({0,.744f,0})*ry(turn)*rx(look-6-16*panic)*rz(1.6f*swing);
 if(lod>1){
 V fair=skin*(woman?1.14f:.961f);
 b.put(head,face,Face,fair);
 b.put(hair,face,Hair,hairCol);
 if(woman)b.oval(face,{0,.048f,-.026f},{.083f,.084f,.096f},Hair,hairCol*.82f);
 b.oval(face,{0,-.115f,-.011f},{.044f,.116f,.048f},Skin,skin);
 b.oval(face,{0,-.055f,.089f},{.021f,.0037f+.008f*panic,.0028f},Plain,{.233f,.061f,.053f});
 b.blob(face,{0,-.06f,.088f},{.015f,.0034f,.0021f},Skin,{1.17f,.819f,.89f});
 bool capOn=id==-1||id%12==9;
 if(capOn)b.put(hat,face*tr({0,.008f,-.004f})*rx(-4)*sc({1.017f,1.293f,.975f}),Fabric,top*.744f);
 for(float side:{-1.f,1.f}){
 b.oval(face,{side*.069f,-.009f,-.001f},{.012f,.024f,.015f},Skin,fair);
 b.blob(face,{side*.008f,-.03f,.104f},{.0036f,.0016f,.0023f},Plain,{.108f,.035f,.018f});
 T eyes=face*tr({side*.03f,.002f,.0782f})*ry(side*16)*rz(side*5);
 b.put(eyePatch,eyes*sc({.0149f,.0053f,.0059f}),Plain,{.511f,.46f,.403f});
 b.blob(eyes,{.0009f*sinf(turn*.1f),.0005f,.0051f},{.0053f,.0049f,.0022f},Plain,{.023f,.019f,.015f});
 b.blob(eyes,{.002f,.0023f,.0071f},{.001f,.0011f,.0005f},Light,{.5f,.54f,.57f});
 b.blob(eyes,{0,.0049f,.003f},{.0159f,.0013f,.0021f},Fabric,hairCol);
 b.blob(eyes*rz(-4*side),{0,.0143f,.0091f},{.019f,.0022f,.0033f},Fabric,hairCol);
 int count=woman?17:7;
 for(int i=0;i<count;i++){
 float a=side*(woman?39+8.84f*i:68+21.f*i);
 float h=woman?.188f+.045f*noise(i*41+id):.048f+i*.011f;
 T r=face*ry(a)*tr({0,.057f,.071f+.003f*sinf(i)})*rz(-side*(5+5*sinf(i+id)));
 b.put(locks,r*sc({.016f,h,woman?.019f:.01f}),Hair,hairCol*(.67f+noise(id+i*11)*.73f));}
 if(woman){
 for(int i=0;i<4;i++){
 T bangs=face*ry(side*(5.f+i*9))*tr({0,.089f,.077f})*rz(side*17);
 b.put(locks,bangs*sc({.018f,.056f+.019f*noise(i+id),.016f}),Hair,hairCol*(.67f+.54f*noise(id+3*i)));}
 if(id>=0&&id%3==1)b.blob(face,{0,.091f,-.099f},{.054f,.051f,.053f},Hair,hairCol);}
 }
 if(id==-4||id==-6){
 T phone=face*tr({-.081f,-.031f,.034f})*rz(-7)*rx(-23)*ry(-20);
 b.put(b.block,phone*sc({.006f,.068f,.033f}),Car,{.022f,.027f,.032f});
 b.cube(phone,{-.007f,.046f,0},{.004f,.011f,.012f},Metal);
 }
 if(id==-5||id==-9){
 b.put(hood,body*tr({0,.461f,-.029f})*sc({1.24f,.164f,1.13f}),Fabric,id==-5?V{.403f,.083f,.042f}:V{.044f,.255f,.068f});}
 if(id==-4||id==-6||id==-7){
 b.cube(body,{0,.421f,.117f},{.123f,.329f,.025f},Fabric,{.724f,.737f,.746f});
 b.cube(body,{0,.382f,.137f},{.044f,.377f,.011f},Fabric,{.046f,.061f,.126f});}
 if(id==-1){
 b.put(hood,body*tr({0,.532f,-.017f})*sc({1,.101f,1}),Fabric,top);
 b.cube(body,{0,.335f,.118f},{.181f,.492f,.039f},Fabric,{.067f,.061f,.054f});
 for(int k=0;k<11;k++)b.cube(body,{0,.163f+k*.033f,.143f},{.168f,.014f,.005f},Fabric,{.701f,.683f,.638f});}
 if(id==-2||id==-3){
 b.cube(body,{0,.31f,.119f},{.067f,.517f,.039f},Fabric,{.092f,.086f,.075f});
 b.put(hood,body*tr({0,.544f,-.02f})*sc({1,.121f,1}),Fabric,top*.82f);
 for(int i=1;i<=3;i++)b.blob(body,{.04f,.135f+i*.075f,.148f},{.0092f,.01f,.004f},Metal);}

 if(!woman&&id%4==0){
 b.cube(body,{0,.421f,.119f},{.12f,.243f,.018f},Fabric,{.672f,.698f,.68f});
 b.cube(body,{0,.38f,.141f},{.029f,.305f,.012f},Fabric,{.15f,.022f,.028f});}
 for(float d:{-1.f,1.f}){
 b.limb(body,{.097f*d,.606f,.084f},{.04f*d,.357f,.131f},.033f,.018f,Fabric,top*.72f);}
 if(id%4!=0)b.cube(body,{0,.18f,.12f},{.009f,.32f,.009f},Fabric,top*.48f);
 }else{
 if(lod==1){
 b.put(midHead,face,Face,skin);
 b.put(midHair,face,Hair,hairCol);
 b.put(human,face*tr({0,-.112f,0})*sc({.04f,.078f,.044f}),Skin,skin);
 for(float sign:{-1.f,1.f}){
 b.put(human,face*tr({.031f*sign,.008f,.081f})*sc({.014f,.005f,.004f}),Plain,dark);
 b.put(human,face*tr({.034f*sign,.019f,.083f})*sc({.018f,.0028f,.003f}),Fabric,hairCol);
 if(woman)b.put(human,face*tr({.055f*sign,-.006f,-.041f})*sc({.034f,.119f,.069f}),Hair,hairCol);}
 b.put(human,face*tr({0,-.054f,.088f})*sc({.018f,.003f+panic*.009f,.004f}),Maw);
 }else{
 b.put(human,face*sc({.084f,.121f,.093f}),Skin,skin);
 b.put(human,face*tr({0,.034f,-.024f})*sc({.093f,woman?.142f:.101f,.097f}),Hair,hairCol);}
 }
 int arm=lod>1?fineSleeve:lod==1?sleeve:rough;
 for(float side:{-1.f,1.f}){
 // Linear travel while the sole is planted cancels the actor's forward speed.
 float cycle=phase/(2*PI)+(side>0?0.f:.5f);cycle-=floorf(cycle);
 float swingTime=max(0.f,cycle*2-1);
 float step=powf(sinf(PI*swingTime),2)*gait;
 float stride=(cycle<.5f?1-4*cycle:-1+2*smooth(swingTime)-2*swingTime*(1-swingTime)*(1-2*swingTime))*gait;
 V hip={side*.102f,pelvis,0};
 V foot={side*.115f,.06f+step*(.142f+.219f*panic),stride*(.339f+.19f*panic)};
 V line=foot-hip;
 V forward=unit(Z-line*(dot(Z,line)/dot(line,line)));
 float leg=.45f+.012f*panic;
 V knee=mix(hip,foot,.503f)+forward*sqrtf(max(.0004f,leg*leg-dot(line,line)*.25f));
 link(root,hip,knee,.092f,Fabric,pants,lod?trousers:rough);
 link(root,knee,foot,.073f,Fabric,pants,lod?trousers:rough);
 if(lod)b.put(shoe,root*tr(foot)*rx(step*21),Fabric,dark);
 V a={side*.174f,.506f,.005f};
 V elbow={side*.243f,.238f+.071f*abs(stride),-.037f-stride*(.132f+.09f*panic)};
 V hand={side*.225f,.004f+.066f*abs(stride)+.23f*panic,.066f-stride*.305f};
 if(id==-1){elbow={side*.22f,.239f,.035f};hand={side*.081f,.338f,.269f};
 if(side>0&&hug<.01f)b.cube(body*tr({0,.36f,.304f})*rx(68)*ry(-11),{},{.147f,.076f,.011f},Metal,{.22f,.207f,.196f});}
 if(id==-2){elbow=mix(V{side*.286f,.249f,-.164f},V{side*.214f,.226f,.023f},.28f*hug);hand={side*.148f,.127f,.117f};}
 if(id==-3){elbow={side*.231f,.231f,.06f};hand={-.017f*side,.29f,.221f};}
 if((id==-4||id==-6)&&side<0){
 elbow={-.226f,.342f,.212f};
 hand={-.109f,.619f,.107f};}
 elbow=mix(elbow,{side*.296f,.443f,.256f},hug);
 hand=mix(hand,{side*.233f,.398f,.482f},hug);
 if(id==-1&&side>0){
 elbow=mix(elbow,{.365f,.504f,-.214f},hug);
 hand=mix(hand,{.486f,.564f,.067f},hug);}
 if(lod){b.put(human,body*tr(a)*sc({.073f,.074f,.079f}),Fabric,top);
 b.put(human,body*tr(elbow)*sc({.059f,.062f,.062f}),Fabric,top);}
 link(body,a,elbow,.069f,Fabric,top,arm);
 link(body,elbow,hand,.057f,Fabric,top,arm);
 if(lod>1){
 T palm=body*axis(hand,hand+unit(hand-elbow))*ry(46*side);
 b.put(handShape,palm*tr({0,.032f,0})*sc({.042f,.064f,.026f}),Skin,skin);
 for(int j=0;j<4;j++){
 float x=(j-1.5f)*.017f,L=.079f-.012f*abs(j-1.3f);
 V p={x,.069f,.003f};V mid={x,.069f+.55f*L,.011f};V end={x,.062f+L,.038f};
 link(palm,p,mid,.0104f,Skin,skin,rough);link(palm,mid,end,.0091f,Skin,skin,rough);
 }
 link(palm,{side*.023f,.024f,0},{side*.048f,.078f,.026f},.013f,Skin,skin,rough);
 }else if(lod)b.put(human,body*tr(hand)*sc({.043f,.075f,.043f}),Skin,skin);
 }
 if(id>0&&id%5==0||id==-1||id==-8||id==-9||id==-10){
 b.put(bag,body*tr({0,.319f,-.164f})*sc({.167f,.269f,.099f}),Fabric,{.028f,.031f,.037f});
 if(lod)for(float d:{-1.f,1.f})link(body,{d*.124f,.571f,-.143f},{d*.177f,.252f,.101f},.023f,Fabric,dark,sleeve);
 }else if(lod&&id%3==0){
 b.cube(body,{-.267f,-.08f,0},{.142f,.262f,.34f},Fabric,textile(id+7));
 link(body,{-.18f,.522f,.076f},{-.268f,-.068f,.131f},.016f,Fabric,dark,sleeve);}
 }

 static float wrap(float v,float size){return v-size*floorf(v/size+.5f);}
 void flee(Camera&cam,float f){
 // Give each person a startle delay. Integrated acceleration keeps the same
 // identity throughout the reverse shot. The lane bends clear of the couple.
 for(int j=0;j<57;j++){
 int id=623+j;
 float v=noise(id*11+2),initial=6.17f+v*9.63f;
 float delay=1307.f+noise(id+15)*36+v*19;
 float t=max(0.f,(f-delay)/24.f),panic=s(0,.43f,t);
 float speed=4.14f+noise(id*8)*1.96f;
 float travel=speed*(t<.43f?t*t/(2*.43f):t-.215f);
 float z=initial-travel;

 float x=(noise(7*id+1)-.5f)*13.92f;
 float avoid=.726f*s(7.1f,4.69f,z)*s(1360,1323,f);
 x+=copysignf(avoid,x+.58f)+.387f*sinf(f*.092f+id)*panic+.29f*t*sinf(id);
 V p={x,0,z};
 float yaw=mix(32.f*cosf(id*1.3f),180+17*sinf(id+.069f*f),s(-.517f,.232f,t>0?t:(f-delay)/24.f));
 float lift=(18.f*noise(7*id)-36.f)*s(1226,1279,f);
 person(tr(p)*ry(yaw),id,id+travel*PI/(.339f+.19f)*.5f,.036f+panic*.964f,
 mix(lift,-1.4f,panic)+4.1f*cosf(.15f*f+id),23*sinf(f*.07f+id),initial<9.5f?2:1,0,.81f*panic);
 }}
 void flow(Camera&cam,T base,float f,int count,float width,float length,int seed,float rush=0,bool bidirectional=true,int maxLod=2){
 for(int i=0;i<count;i++){
 int id=seed+i;
 float speed=(1.07f+noise(id*8)*.63f)*(1+1.91f*rush);
 float dir=bidirectional&&i%2?-1.f:1.f;
 float x=(noise(7*id+1)-.5f)*width+.13f*sinf(.068f*f+id);
 // Fix identity once at the center of a take. People leave the frame
 // by walking out, without teleporting to the other end of the lane.
 float middle=seed==411||seed==57?411.f:seed==851?519.f:seed==13||seed==313||seed==26||seed==113?641.f:seed==62?750.f:seed==701?899.f:seed==93?1201.f:61.f;
 float z=wrap((noise(7*id+2)-.5f)*length+speed*dir*middle/24.f,length)+speed*dir*(f-middle)/24.f;
 float phase=id+f*PI*speed/(48*(.339f+.19f*rush));
 float tilt=sin(.034f*f+id)*5.f;
 int lod=min(maxLod,(seed==313||seed==851)?1:(count>40?1:2));
 person(base*tr({x,0,z})*ry((dir<0?180:0)+6*sinf(.013f*f+id)),id,phase,1,tilt,19*sinf(.031f*f+id*2.7f),lod,0,rush);
 }}
 void milling(Camera&cam,T base,float f,int count,float width,float length,int seed,float attention=0,float fear=0){
 for(int i=0;i<count;i++){
 int id=i+seed;
 float u=noise(id*11+1),v=noise(id*11+2);
 float seedAngle=360*noise(id*7);
 float direction=cam.forward().z>0?-1.f:1.f;
 float z=(v-.5f)*length+direction*fear*(1+5*noise(id));
 V p=base({(u-.5f)*width,0,z});
 float turn=mix(seedAngle,180+22*sinf(f*.042f+id),attention);
 turn=mix(turn,(direction<0?180.f:0.f)+26*cosf(f*.027f+id),fear);
 person(tr(p)*ry(turn),id,f*(.114f+fear*.26f)+id,.032f+.96f*fear,-attention*39+13*sinf(f*.052f+id),18*sinf(f*.023f+id),count>100?0:count>20?1:2,0,fear);
 }}
};
