#pragma once
#include <string>
const std::string shaderSource=std::string(R"HLSL(
cbuffer Camera : register(b0){
float4 eye, rightV, upV, direction, sun, lightX, lightY, focus, settings, lightPt, anim, mode, res, grade[7], optics, flare,profile[24],optical[24],gains[64],blockers[24],lobes[108],patchCtrl;
};
struct Obj{float4 x,y,z,o,tint;};

Texture2D<float4> noiseTex : register(t1);
Texture2D<float> shadowTex : register(t2);
Texture2D<float4> sceneTex : register(t3);
Texture2D<float4> bloomTex : register(t4);
Texture2D<float> depthTex : register(t5);
Texture2D<float4> particles : register(t6);
Texture2D<float> aoTex : register(t7);
Texture2D<float> signs : register(t8);
Texture2D<float4> scaleTex : register(t9);
TextureCube<float4> probeTex : register(t10);
Texture2D<float> beverage : register(t11);
Texture2D<float4> defocusTex : register(t12);
Texture2DArray<float4> profiles:register(t13);
SamplerState wrapS : register(s0);
SamplerComparisonState compareS : register(s1);
SamplerState clampS : register(s2);
struct Vertex{float3 p:POSITION;float3 n:NORMAL;float2 uv:TEXCOORD;float4 ix:TEXCOORD1;float4 iy:TEXCOORD2;float4 iz:TEXCOORD3;float4 io:TEXCOORD4;float4 it:TEXCOORD5;};
Obj getObj(Vertex v){Obj b;b.x=v.ix;b.y=v.iy;b.z=v.iz;b.o=v.io;b.tint=v.it;return b;}
struct Surface{float4 h:SV_Position;float3 p:POSITION;float3 n:NORMAL;float2 uv:TEXCOORD;float3 sculpt:TEXCOORD2;nointerpolation float4 tint:COLOR0;nointerpolation float4 attr:COLOR1;};
float3 lightMap(float3 p){float3 d=(p-focus.xyz)*focus.w;return float3(dot(lightX.xyz,d),dot(lightY.xyz,d),.5-.185*dot(sun.xyz,d));}
float3 world(Obj b,float3 p){return b.o.xyz+b.x.xyz*p.x+b.y.xyz*p.y+b.z.xyz*p.z;}
float3 modelPos(Obj o,float3 p){
 if(o.o.w==27){
 float w=smoothstep(1.11,1.89,p.z)*(1-smoothstep(.71,1.19,abs(p.x)));
 float h=p.y+.879+.152*p.x*p.x;
 float drop=.226*o.tint.w*w*smoothstep(.065,-.082,h);
 p.y-=drop;p.z-=drop*.172;}
 return p;
}
float4 lightVS(Vertex v):SV_Position{Obj o=getObj(v);return float4(lightMap(world(o,modelPos(o,v.p))),1);}
Surface mainVS(Vertex v){
 Obj b=getObj(v);Surface i;
 i.sculpt=v.p;i.p=world(b,modelPos(b,v.p));float3 q=i.p-eye.xyz;float d=dot(q,direction.xyz);
 float2 xy=float2(dot(q,rightV.xyz)*rightV.w,dot(q,upV.xyz)*upV.w)+d*settings.xy;
 i.h=float4(xy,d*1.00006-.06,d);
 i.n=normalize(b.x.xyz*(b.x.w*v.n.x)+b.y.xyz*(b.y.w*v.n.y)+b.z.xyz*(b.z.w*v.n.z));
 i.uv=v.uv;i.tint=b.tint;
 i.attr=float4(b.o.w,rsqrt(b.x.w),rsqrt(b.y.w),rsqrt(b.z.w));if(b.o.w==31)i.attr.yzw=v.p;return i;
}
Surface smokeVS(Vertex v){
 Obj b=getObj(v);Surface i=(Surface)0;
 float t=b.tint.w*13.7+anim.x*.0024;
 float2 q=float2(v.p.x*cos(t)-v.p.y*sin(t),v.p.x*sin(t)+v.p.y*cos(t));
 float3 p=b.o.xyz+b.x.x*q.x*rightV.xyz+b.y.y*q.y*upV.xyz;
 float3 ray=p-eye.xyz;float z=dot(ray,direction.xyz);
 i.h=float4(float2(dot(ray,rightV.xyz)*rightV.w,dot(ray,upV.xyz)*upV.w)+z*settings.xy,z*1.00006-.06,z);
 i.uv=v.p.xy;i.p=p;i.tint=b.tint;i.attr=float4(b.x.x,b.z.z,z,b.o.w);
 return i;
}
float4 smokePS(Surface i):SV_Target{
 float depth=.06/(1.00006-depthTex.Load(int3(min(int2(mode.zw*res.xy)-1,int2(i.h.xy*mode.zw*res.xy/ceil(mode.zw*.25))),0)));
 float radius=i.attr.x;
 float soft=saturate((depth-i.attr.z+.08*radius)/(.68*radius));
 float r=dot(i.uv,i.uv);
 float2 p=i.uv*.27+i.tint.w+float2(.00038,-.0007)*anim.x;
 float n=noiseTex.Sample(wrapS,p).r*.59+noiseTex.Sample(wrapS,p*2.87).r*.28+noiseTex.Sample(wrapS,p*6.5).r*.13;
 float aa=i.attr.y*soft*saturate(i.attr.z/radius);
 if(i.attr.w>0)return float4(aa*i.tint.rgb*exp2(-6.2*r)*(n+.43),0);
 float ratio=saturate(1-r);
 float a=saturate(aa*ratio*ratio*smoothstep(.21,.7,n));
 return float4(i.tint.rgb*(.37+1.21*n)*a,a);
}
float hash(float2 p){float3 a=frac(p.xyx*.1031);a+=dot(a,a.yzx+33.33);return frac((a.x+a.y)*a.z);}
float3 sky(float3 ray){
 float u=saturate(ray.y);
 float a=saturate(dot(ray,sun.xyz));
 float3 hue=lerp(float3(.604,.76,.984),float3(.04,.153,.348),pow(u,.46));
 float2 p=ray.xz/(.18+abs(ray.y))*.11+anim.x*.000006;
 float c=noiseTex.SampleLevel(wrapS,p,1).r*.75+noiseTex.SampleLevel(wrapS,p*3.2,1).r*.25;
 hue+=smoothstep(.47,.72,c)*.095;
 hue+=float3(1,.87,.67)*(.45*pow(a,6)+2*pow(a,120)+16*pow(a,1350));
 return hue;
}
float vis(float3 p,float3 n){
 float3 q=lightMap(p+n*.0014/focus.w);
 if(max(abs(q.x),abs(q.y))>.99||q.z<0||q.z>=.999)return 1;
 float2 uv=q.xy*float2(.5,-.5)+.5;
 return shadowTex.SampleCmpLevelZero(compareS,uv,q.z-.00028);
}
float3 metalEnv(float3 r,float rough){
 float h=smoothstep(-.16,.16,r.y);
 float f=noiseTex.SampleLevel(wrapS,r.xz*.18+float2(.1,r.y*.6),rough*4).x;
 float facades=.22+.54*smoothstep(.35,.68,f)+.25*smoothstep(.84,.91,frac(atan2(r.x,r.z)*5));
 float3 env=lerp(float3(.091,.097,.114)*facades,float3(.217,.288,.402)+.24*(1-abs(r.y)),h);
 env*=lerp(1,.23+facades*.3,smoothstep(.4,.49,f)*saturate(1-abs(r.y)*3));
 float t=atan2(r.x,r.z)*3.81972;
 float strip=smoothstep(.03,.14,frac(t))*smoothstep(.99,.81,frac(t));
 float window=smoothstep(.27,.64,noiseTex.SampleLevel(wrapS,float2(floor(t)*.137,floor(r.y*9)*.18),1).r);
 float ground=.12+.48*window+.49*pow(saturate(1-abs(r.y)*1.3),5);
 env*=.74+.59*smoothstep(.27,.68,f);
 env+=float3(.144,.145,.144)*ground*(.92+.08*strip)*(1-smoothstep(-.09,.49,r.y));
 env+=float3(.53,.59,.64)*pow(saturate(dot(r,normalize(float3(-.64,.66,.44)))),46.0);env+=float3(1,.93,.79)*(1.8*pow(saturate(dot(r,sun.xyz)),19)+smoothstep(.95,1,abs(r.z))*.16);
 float3 reflected=probeTex.SampleLevel(clampS,r,rough*9.18+.31).rgb;
 float3 softbox=pow(saturate(dot(r,normalize(float3(.11,-.53,.73)))),22)*float3(.27,.24,.182);
 return lerp(env,reflected,.388)+softbox;
}
)HLSL")+std::string(R"HLSL(

// Offline metering uses an octahedral direction and a finish index.
// No rendered light depends on screen coordinates.
float4 recordLight(float3 d,int layer){
 d/=max(.0001,dot(abs(d),1));
 float2 p=d.z<0?(1-abs(d.yx))*float2(d.x<0?-1:1,d.y<0?-1:1):d.xy;
 return float4(.5+.5*p,layer/16.,1);
}
float3 meter(float3 d,int layer){
 int b=9*clamp(layer,0,11);
 if(lobes[b].w<.5)return 1;
 float3 e=lobes[b].rgb+lobes[b+1].rgb*d.x+lobes[b+2].rgb*d.y+lobes[b+3].rgb*d.z;
 e+=2*(lobes[b+4].rgb*d.x*d.y+lobes[b+5].rgb*d.y*d.z+lobes[b+6].rgb*d.z*d.x);
 e+=lobes[b+7].rgb*(d.x*d.x-d.y*d.y)+lobes[b+8].rgb*(1.5*d.z*d.z-.5);
 return exp2(clamp(e,-1.721,1.137));
}

int surfaceIndex(int m,float seed,float3 n){
 if(m==3)return 1;
 if(m==27||m==46)return 2;
 if(m==44)return seed<0?3:4;
 if(m==45)return seed<0?5:6;
 if(m==49)return 7;
 if(m==1){
 if(seed>=10&&seed<20)return (int)seed;
 if(seed==8||seed==9)return (int)seed;
 if(seed==5||seed==6)return (int)seed+15;
 return 0;}
 if(m==61)return (int)seed==1?dot(n,float3(.757,0,.653))>.6?22:23:
 (int)seed==3?24:(int)seed==5?25:(int)seed==6?26:27;
 if(m==31)return 28;
 if(m==10)return 29;
 if(m==47||m==30)return 30;
 return 0;
}
float2 chartCoord(int m,float2 uv){
 if(m==3)uv.y=(uv.y+.048)*.983;
 return saturate(uv);}
float3 respond(float3 col,int chart,float2 uv,float3 oriented){
 if(chart==0)return col;
 if(patchCtrl.w!=0)col=(col+.017)*exp2(patchCtrl.w)-.017;
 if(patchCtrl.y>0){
 float2 reflected=recordLight(oriented,0).xy;
 float2 surface=lerp(.5/patchCtrl.z,1-.5/patchCtrl.z,uv);
 float2 projected=lerp(.5/patchCtrl.z,1-.5/patchCtrl.z,reflected);
 float base=patchCtrl.x+2*chart;
 float3 p=profiles.SampleLevel(clampS,float3(surface,base),0).rgb;
 float3 r=profiles.SampleLevel(clampS,float3(projected,base+1),0).rgb;
 float3 gain=clamp((255*(p+r)-256)/42.3,-2.62,3.37);
 col=max(.0001,(col+.017)*exp2(gain)-.017);}
 return col;
}

)HLSL")+std::string(R"HLSL(
float3 silverWorld(float3 p,float3 n,float3 r,float rough,out float access){
 float3 adjusted=normalize(r+clamp((p-float3(0,24,0))/81,-.39,.39));
 float3 block=probeTex.SampleLevel(clampS,adjusted,2.18+rough*6.29).rgb;
 float3 high=float3(.281,.361,.489)+float3(.29,.336,.31)*(1-abs(r.y));
 float3 low=float3(.066,.071,.073)*(.836+.54*max(0,-r.z));
 float skyline=smoothstep(-.19,.31,r.y+.137*r.x);
 float3 radiance=lerp(lerp(low,high,skyline),block,.682);
 float shade=0,occ=0,mass=0;
 [loop]for(int k=0;k<(int)optics.w;k++){
 float4 a=blockers[k];
 float3 dp=a.xyz-p;
 float d2=max(.007,dot(dp,dp));
 float id=rsqrt(d2);
 float3 dir=dp*id;
 float cone=min(1,a.w*a.w/d2);
 float hemi=saturate(dot(dir,n)*1.34);
 float t=dot(dir,r);
 float coverage=smoothstep(1-.63*cone-rough*.261,1-.32*cone,t);
 float value=coverage*hemi*cone/(cone+.79*rough*rough);
 shade=max(shade,value);
 occ+=hemi*cone;
 mass+=a.w<0?value:0;}
 access=1/(1+.723*occ);
 float3 bounce=lerp(float3(.038,.037,.041),float3(.013,.015,.016),saturate(mass));
 radiance=lerp(radiance,bounce,shade*.937);
 float area=pow(saturate(dot(r,normalize(float3(.579,-.38,.625)))),35);
 float stripe=pow(saturate(dot(r,normalize(float3(.776,.15,.62)))),122);
 float edge=pow(saturate(dot(r,normalize(float3(-.671,.455,.322)))),39.6);
 float solar=pow(saturate(dot(r,sun.xyz)),47);
 radiance+=(float3(1,.957,.827)*(.184*area+.69*stripe+.668*solar)+float3(.183,.218,.264)*edge)*(1-shade);
 return radiance;
}

float stripe(float p,float halfwidth){float a=abs(frac(p)-.5);float w=clamp(fwidth(p)*.45,.0001,.24);return 1-smoothstep(halfwidth-w,halfwidth+w,a);}
float3 city(float3 p,float3 n,float2 uv,float4 attr,float seed,float3 ref,int m,float3 tint){
 float a=abs(n.z)>abs(n.x)?p.x:p.z;
 float y=p.y;
 float2 q=float2(a/(m==13?1.67:2.7),y/(m==13?2.6:3.2))+seed;
 float j=hash(floor(q));float2 tile=frac(q);
 float vertical=stripe(q.x,m==13?.459:.349);
 float glass=vertical*stripe(q.y,m==13?.452:.3);
 if(m==32 && abs(n.y)<.3){q.x=uv.x*54;glass=stripe(q.x,.456)*stripe(y/3.75,.456);}
 float3 wall=tint*(.47+.13*noiseTex.Sample(wrapS,p.xy*.046).r)*(.77+.23*tile.y);
 float3 pane=lerp(float3(.016,.022,.028),float3(.165,.269,.394),saturate(.28+ref.y*.71+.27*j));
 float2 floorTile=float2(q.x*2,y/.83);
 float roller=smoothstep(.03,.11,tile.y-j*.7)*smoothstep(.49,.54,j);
 float diffuse=step(.54,hash(float2(floor(q.x*.33),floor(q.y))))*.43;
 pane*=.44+.38*j+diffuse*.26;
 pane+=lerp(float3(.054,.07,.092),float3(.172,.189,.205),j)*roller;
 float glare=pow(saturate(dot(sun.xyz,ref)),6);
 pane+=glare*float3(.654,.556,.449);
 float aw=abs(tile.x-.5);
 pane*=.73+.27*stripe(floorTile.x,.427);
 pane+=.055*stripe(q.x*4,.062)+.028*stripe(q.y*9,.088);
 float interior=smoothstep(.84,.89,j)*step(.68,tile.y)*stripe(q.x*2,.36);
 pane+=interior*float3(.56,.471,.28);
 pane+=pow(saturate(dot(sun.xyz,ref)),220)*4;
 pane+=.02*stripe(q.y*6,.3);
 if(j>.94)pane+=float3(.22,.17,.11);
 if(abs(n.y)>.5)return wall;
 float3 col=lerp(wall,pane,glass);
 col*=1-.29*stripe(q.y-.32,.056)*(1-glass);
 if(m==13||m==32)col+=.118*stripe(q.x-.5,.022)+.051*stripe(q.y-.49,.035);
 return col;
}
)HLSL")+std::string(R"HLSL(
[earlydepthstencil]
float4 mainPS(Surface i):SV_Target{
 int m=(int)i.attr.x;float seed=i.tint.w;float3 c=i.tint.rgb;
 float3 p=i.p,delta=eye.xyz-p;float dist=length(delta);float3 v=delta/dist;
 float3 n=normalize(i.n);if(dot(n,v)<0)n=-n;
 float2 uv=i.uv;
 if(m==26&&anim.z>0){
 float gr=hash(floor(i.h.xy*.78));float pos=p.y*10;
 float ridge=.35+.65*pow(abs(cos(pos*6)),3);
 float sheen=.75+.24*sin(p.x*6-anim.x*.028);
 float3 letter=float3(.79,.82,.91)*(ridge+.16*gr)*sheen;
 if(seed>.5){
 float gain=smoothstep(3566,3611,anim.x)*(1-smoothstep(3818,3847,anim.x));
 float run=smoothstep(3623,3701,anim.x)*(1-smoothstep(3762,3806,anim.x));
 float3 gray=float3(.139,.157,.235)*(.46+1.54*gr);
 float3 gleam=lerp(gray,float3(.389,.436,.612),gain);
 float speck=hash(floor(i.h.xy*1.21)+12.1);
 gleam+=float3(.288,.284,.352)*(.549*gr+.841*speck-.24);
 gleam+=float3(.191,.154,.149)*sin(p.x*14.15+1.47+anim.x*.00083);
 gleam+=float3(.114,.09,.106)*run*(.43+p.x);
 gleam+=float3(.546,.47,.681)*saturate(1-abs(p.x+.375)*15)*gain;
 gleam*=.121+.879*gain;
 letter=seed>1.5?float3(.661,.56,.612)*(.53+.34*run)*gain:gleam;}
 return float4(max(.02,letter),1);}
 if(mode.y==4){
 float depth=dot(direction.xyz,p-eye.xyz);
 float w=saturate(log2(1+depth*1.5)*.136);
 float3 ramp=lerp(float3(.96,.43,.09),float3(.049,.64,.63),smoothstep(.07,.59,w));
 ramp=lerp(ramp,float3(.006,.015,.05),smoothstep(.49,1,w));
 return float4(ramp,1);}
 if(mode.y==6)return float4(m/64.,0,0,1);
 if(mode.y==5){return float4(.03+.81*frac((m+1)*float3(.4331,.7183,.1777)),1);}
 if(mode.y==2)return float4(.5+.5*n,1);
 if(mode.y==1)return float4(.06,.91,.7,1);
 int layer=0; bool suit=false; float lacquer=0;
 float3 albedo=c,em=0;float met=0,rough=.66,ao=1,envScale=1;
 float2 tile=(p.xy+p.zz*float2(.71,.411)+p.xz*.22);
 float4 ns=noiseTex.Sample(wrapS,tile*.069);
 if(m==1||m==2||m==3||m==4||m==5||m==27||m==38||m==44||m==45||m==46||m==49){
 suit=m!=38;
 float red=m==2?1:0;
 float q=abs(uv.x-.5)*6.2831853;
 if(m==3){
 float u=abs(sin(q)),h=uv.y;
 float band=.558+.023*pow(u,.72)+.086*smoothstep(.571,.937,u);
 float inner=.574+.587*pow(u,1.28);
 red=smoothstep(band-.009,band+.009,h)*(1-smoothstep(inner-.018,inner+.01,h));
 float belt=.063+.256*pow(saturate(1.191*u),.747)-.102*smoothstep(.621,1,u);
 red=max(red,1-smoothstep(belt-.009,belt+.009,h));
 red=max(red,(1-smoothstep(.004,.032,u))*smoothstep(.706,.723,h));
 red=max(red,smoothstep(.819,.88,h)*smoothstep(.46,.711,u));
 red=max(red,smoothstep(.818,.883,h)*smoothstep(.098,.136,u)*smoothstep(.931,1.045,h));
 float t=abs(i.sculpt.x)-.456-.155*(h-1)*14.7;
 red*=1-smoothstep(.886,.96,h)*.478*exp(-t*t*14);
 red=lerp(red,.02,smoothstep(.775,.932,u)*smoothstep(.721,.806,h)*(1-smoothstep(.845,.924,h)));
 if(q>1.57)red=max(red,1-smoothstep(.11,.19,u));
 }
 if(m==4)red=smoothstep(.29,.31,uv.y+.21*cos(uv.x*6.283))*(1-smoothstep(.73,.75,uv.y+.19*cos(uv.x*6.283)));
 if(m==5)red=1-smoothstep(.21,.23,uv.y+.092*cos(uv.x*12.566));
 if(m==44){
 float a=sin(uv.x*6.283)*seed;
 float v=uv.y;
 red=smoothstep(.152,.165,v-.062*a)*(1-smoothstep(.228,.245,v-.193*a))*smoothstep(-.59,-.35,a);
 red=max(red,smoothstep(.101,.167,v)*smoothstep(.32,.47,a)*smoothstep(.721,.582,v));
 red=max(red,smoothstep(.487,.508,v-.042*a)*smoothstep(-.087,.136,a)*(1-smoothstep(.563,.592,v-.32*a)));
 float wedge=smoothstep(.315,.848,abs(cos(q)))*smoothstep(.025,.091,.143-v);
 float y=i.sculpt.y;
 float x=abs(i.sculpt.x);
 float seam=1-smoothstep(3.36,4.41,x);
 float cap=smoothstep(9.32,10.11,y)*(1-smoothstep(12.34,13.46,y));
 red=lerp(max(wedge,red),seam*cap,1-smoothstep(.012,.104,v));
 }
 if(m==45){
 float inner=sin((uv.x-.5)*6.283)*seed;
 float band=.119+.238*smoothstep(-.67,.96,inner)+.017*sin(2*q-.35);
 red=1-smoothstep(band-.009,band+.009,uv.y);
 }
 if(m==49)red=.134+.866*smoothstep(.412,.881,abs(sin(q)));
 if(m==27)red=smoothstep(2.83,3.04,q)*smoothstep(.48,.55,uv.y);
 layer=m==27?3:m==1?4:m==38?0:red>.47?2:1;
 lacquer=red;
 albedo=lerp(float3(.312,.353,.346),float3(.274,.022,.053),red)*c;
 if(m==45)albedo*=.947;
 if(m==3)albedo*=1.053+.186*smoothstep(.651,.36,uv.y);
 float4 patina=noiseTex.Sample(wrapS,uv*float2(1.46,.911));
 rough=.185+.116*patina.x+.007*red;met=.793-.13*red;
 albedo*=.857+.297*patina.x;
 float2 qBrush=uv*float2(1.582,1.182);
 float4 grainA=noiseTex.Sample(wrapS,qBrush);
 float4 grainB=noiseTex.Sample(wrapS,qBrush*2.19);
 float3 wind=float3(grainA.r,grainB.r,patina.r);
 n=normalize(n+(.169-.056*red)*(wind-.5)+(.029+.011*red)*(patina.gba-.5));
 n=normalize(n+.011*(noiseTex.Sample(wrapS,tile*.85).gba-.5));
 envScale=(m==27?.928:1.008)+.071*patina.r;
 if(m==3){
 float throat=smoothstep(.881,1.132,uv.y);
 float occ=1-.44*throat;
 albedo*=occ;envScale*=occ;rough+=throat*.045;}
 if(m==49){envScale=.659;met=.71;rough=.326;albedo*=.472;}
 if(m==27){
 float3 a=i.sculpt;
 float u=abs(a.x);
 float f=1-smoothstep(.704,.881,u);
 float t=a.y+.879+.152*a.x*a.x-.011*exp(-a.x*a.x*69);
 float h=t/(.31+.69*sqrt(saturate(1-u*u*1.137)));
 float slit=(1-smoothstep(.058+seed*.035,.118+seed*.038,abs(h+.007)))*f*smoothstep(1.4,1.75,a.z);
 float cavity=.449*exp(-h*h*28)*f*smoothstep(1.4,1.76,a.z);
 albedo*=1-.93*slit;
 ao*=(1-.842*slit)*(1-cavity);
 rough=lerp(rough,.58,slit);
 met*=1-slit;
 envScale*=1-.993*slit;
 float groove=smoothstep(1.4,1.72,a.z)*exp(-pow(abs(h+.31)*11,2))*(1-smoothstep(.52,.761,u));
 float lowerJaw=smoothstep(-1.857,-2.192,a.y);
 ao*=(1-.71*groove)*(1-.691*lowerJaw);
 envScale*=1-.63*lowerJaw;
 rough=lerp(rough,.481,lowerJaw);
}
 }
 if(m==46){float h=abs(uv.y-.5);float outer=abs(uv.x-.5)*2;
 float split=smoothstep(.041+seed*.18,.083+seed*.16,h+.033*outer);
 rough=.32;met=.76*split;albedo=float3(.34,.38,.43)*(.05+.93*split);ao=.27+.73*split;envScale=split;}
 if(m==6||m==7||m==12||m==37||m==40){
 em=(m==6?float3(2.03,1.32,.403):m==7?float3(.031,1.038,.776):m==12?float3(1.62,.037,.066)*(.093+seed):m==37?float3(.369,.228,.111):c*2.7);
 em*=(.16+.91*pow(saturate(dot(v,n)),1.31))*(.923+.156*ns.z);albedo=.025;rough=.22;
 if(m==12){float vessel=noiseTex.Sample(wrapS,uv*float2(.71,.31)).x;em*=.41+.81*vessel;rough=.337;albedo=float3(.039,.008,.011);}
 if(m==6||m==7){float grain=noiseTex.Sample(wrapS,uv*1.65).x;
 float a=saturate(dot(v,n));em*=.45+.46*grain+.315*a;em+=float3(.231,.229,.287)*a*a*a*a;
 if(m==6&&seed>1){
 float radial=uv.y;
 float3 q=i.sculpt;
 float dust=noiseTex.Sample(wrapS,q.xy*.266).r;
 float fine=noiseTex.Sample(wrapS,q.xy*.953).z;
 float mesh=.88+.19*fine;
 float shell=(1-smoothstep(.646,.991,radial))*(1.164-.388*radial);
 float3 hot=lerp(float3(1.21,.267,.037),float3(1.863,1.335,.364),sqrt(shell));
 em=hot*(.13+shell)*mesh*(.561+.69*dust)*(.73+.39*a)+pow(shell,4)*float3(.471,.39,.283);
 albedo=float3(.11,.064,.021);rough=.339;}}
 
 }
 if(m==8){albedo=float3(.012,.013,.018);rough=.48;}
 if(m==9){albedo=c*float3(.081,.011,.018)*(.77+.491*ns.x);rough=.241;n=normalize(n+.147*(ns.gba-.5));}
 if(m==13){float r=noiseTex.Sample(wrapS,tile*.491).r;float3 v=noiseTex.Sample(wrapS,tile*1.97).gba;albedo=c*(.076+.21*r+.117*v.r);rough=.73;n=normalize(n+.36*(v-.5));}
)HLSL")+std::string(R"HLSL(
 if(m==10||m==30||m==47||m==31){
 float2 st=uv*float2(1.39,.811);
 float4 dermis=scaleTex.Sample(wrapS,st);
 float4 micro=scaleTex.Sample(wrapS,st*2.61);
 float3 dp1=ddx(p),dp2=ddy(p),q1=cross(dp2,n),q2=cross(n,dp1);
 float2 ta=ddx(st),tb=ddy(st);
 float3 tanS=q1*ta.x+q2*tb.x,tanT=q1*ta.y+q2*tb.y;
 float inv=rsqrt(max(1e-19,max(dot(tanS,tanS),dot(tanT,tanT))));
 float2 grad=1.79*(dermis.ba-.5)+.91*(micro.ba-.5);
 float2 tissueXY=uv*float2(.598,2.41)+.051*ns.x;
 float4 tissue=noiseTex.Sample(wrapS,tissueXY);
 float dip=abs(tissue.r-.498);
 float wr=smoothstep(.0,.058,dip);
 float band=sin(uv.y*59+tissue.x*4.1+uv.x*9+ns.r*2.28);
 n=normalize(n-(tanS*grad.x+tanT*(grad.y+.163*band))*inv+(tissue.gba-.5)*.117+.116*(ns.gba-.5));
 float3 scales=lerp(float3(.061,.054,.051),float3(.318,.244,.191),saturate(1.26*dermis.g-.1));
 if(m==30)scales=lerp(scales,float3(.022,.022,.026),.811);
 if(m==47)scales=lerp(scales,float3(.19,.199,.201),.49);
 float cavity=dermis.r*micro.r;
 albedo=scales*c*(.316+1.07*cavity)*(.84+.16*wr)*(.74+ns.x*.52);
 ao=.265+.735*saturate(cavity*1.12);rough=(m==30?.297:.304)+.156*dermis.g+.142*(1-dermis.r);met=.093;
 }
 if(m==31){
 // Interior light through the thinner interstices of the dorsal scutes.
 float3 local=i.attr.yzw;
 float a=atan2(local.y-2.96,local.z+4.19);
 float2 uvw=float2(local.x*.456,a*8.32);
 float2 key=floor(uvw+.5);
 float h1=hash(key),h2=hash(key+float2(76,17));
 float2 d=(uvw-key)-.397*(float2(h1,h2)-.5);
 float4 vein=scaleTex.Sample(wrapS,uv*float2(3.31,2.943));
 d+=(vein.ba-.5)*.052;
 float distance=length(d*float2(.922+.359*h1,1.13-.404*h2));
 float group=1-smoothstep(1.39,2.431,abs(key.x-.381*sin(key.y)));
 float taper=smoothstep(.022,.091,uv.y)*smoothstep(1,.932,uv.y)*smoothstep(-.6,2.7,local.y);
 float amp=seed*group*taper*(.913+.346*sin(anim.x*.093+h1*6.28));
 amp*=smoothstep(.123,.382,h1+.042);
 float core=1-smoothstep(.104,.234+.063*h2,distance);
 float glow=exp2(-21.3*distance*distance);
 em+=amp*float3(1.72,.031,.067)*(core*.89+glow*.548)*(.584+.53*vein.x);
 albedo=lerp(albedo,float3(.243,.029,.052),saturate(amp*core*.587));
 rough=lerp(rough,.347,glow);ao=lerp(ao,1,glow);
 }
 if(m==47&&lightPt.w>.01){
 float2 st=uv*float2(1.24,.49)+float2(.0,anim.x*.009);
 float4 ash=noiseTex.Sample(wrapS,st);
 float r=noiseTex.Sample(wrapS,st*float2(2,.73)+ash.r*.079).r;
 float veins=smoothstep(.04,.28,abs(frac(r*3.4+ash.x*.71)-.5));
 float3 fire=lerp(float3(.038,.7,.336),float3(.12,2.11,1.61),1-veins);
 em+=lightPt.w*fire*(.29+ash.r)*smoothstep(.12,.38,uv.y)*smoothstep(.982,.642,uv.y);
 }
 if(m==11){float4 stains=noiseTex.Sample(wrapS,uv*float2(.77,.145));albedo=lerp(float3(.219,.123,.079),float3(.787,.71,.546),smoothstep(.196,.842,uv.y+seed*.24))* (.674+.397*stains.x);rough=.288;n=normalize(n+.067*(stains.gba-.5));}
 if(m==14||m==15||m==32||m==33){
 albedo=city(p,n,uv,i.attr,seed,reflect(-v,n),m==14?13:m,c);
 if(m==14||m==32){em=.51*albedo;rough=.3;met=.21;}else rough=.74;
 }
 if(m==16||m==42){float2 q=p.xz;float r=noiseTex.Sample(wrapS,q*.14).x;
 albedo=c*(.14+r*.087);if(m==42)albedo*=.69+.31*stripe(q.x/.8,.475)*stripe(q.y/.58,.47);
 rough=.78;ao=.84;}
 if(m==17)albedo=float3(.76,.75,.69)*(.7+.45*ns.x);
 if(m==18||m==41){
 float rowId=floor(frac(abs(seed)*.137)*32);
 float2 coords=float2(uv.x,(rowId+lerp(.98,.02,uv.y))/64);
 float glyph=signs.SampleGrad(clampS,coords,ddx(coords),ddy(coords)).r;
 albedo=lerp(c,float3(.94,.95,.95),glyph);em=albedo*.23;rough=.43;
 }
 if(m==19){float4 bark=noiseTex.Sample(wrapS,uv*float2(1.3,.166));albedo=float3(.095,.069,.048)*(.21+bark.x);n=normalize(n+.59*(bark.gba-.5));}
 if(m==20){float4 leaf=noiseTex.Sample(wrapS,uv*1.42);leaf.r=saturate(leaf.r*1.12);n=normalize(n+(leaf.gba-.5)*1.18);albedo=c*float3(.156,.202,.066)*(.37+.94*leaf.r);ao=.79;em=albedo*.163;}
 if(m==21||m==29){albedo=c*float3(.503,.289,.189);rough=.56;em=albedo*.057;
 if(m==29)albedo*=.967+.091*noiseTex.Sample(wrapS,uv*7.81).r;}
 if(m==48){float strand=noiseTex.Sample(wrapS,uv*float2(2.9,.146)).r;albedo=c*(.51+.89*strand);rough=.43;}
 if(m==22){rough=.87;float4 weave=noiseTex.Sample(wrapS,uv*3.91);albedo*=.816+.349*weave.r;
 n=normalize(n+.101*(weave.gba-.5));}
 if(m==23){rough=.224;met=.41;}
 if(m==25){albedo=.08;em=c*(2+2*ns.x);}
 if(m==26){albedo=c;em=c*.54;}
)HLSL")+std::string(R"HLSL(

 if(m==61){
 // Dielectric curtain wall. Minor pane rotations, the shallow interior
 // cavity and blind variation are fixed in building-local coordinates.
 float3 refl=reflect(-v,n);
 int style=(int)round(seed);
 float h=i.attr.z*2;
 float w=abs(i.sculpt.z)>.995?i.attr.y*2:i.attr.w*2;
 float front=dot(n,float3(.757,0,.653));
 float illum=smoothstep(.29,.77,front);
 float curtains=style==1?.65:style==3?1.09:style==5?1.16:1.32;
 float rise=style==1?1.15:style==3?2.04:style==5?2.345:2.78;
 float cap=style==1?1.26:style==3?.45:.34;
 float2 count=max(2,round(float2(w/curtains,(h-cap)/rise)));
 float2 q=float2(uv.x,(uv.y*h)/(h-cap))*count;
 float2 cell=floor(q),at=frac(q)-.5;
 float tint=hash(cell+seed*67);
 float light=hash(cell.y*float2(.73,.32));
 float column=hash(float2(.228*cell.x,style));
 float width=saturate(1.17-fwidth(q.x)*1.033);
 float streak=.5+.5*noiseTex.Sample(wrapS,float2(q.x*.452,q.y*.016)).r;
 float frame=1-stripe(q.x,.439)*stripe(q.y,.451);
 float screen=stripe(q.x,.359)*stripe(q.y+.071,.325);
 float cavity=pow(saturate(.914-.51*at.y-.36*abs(at.x)),4);
 float roller=smoothstep(.25,.35,at.y-light*.37+tint*.37);
 float reflections=.618+.226*light+.126*tint+.131*column;
 float3 col=lerp(float3(.041,.052,.082),float3(.065,.097,.127),.49+refl.y*.414);
 col*=.89+.37*screen;
 col+=.037*frame;
 col+=.017*step(.892,tint)*roller;
 if(style==1){
 float sunlit=smoothstep(.27,1,uv.y);
 float3 lift=lerp(float3(.073,.144,.171),float3(.282,.247,.266),sunlit);
 float3 sunC=float3(1,.824,.757);
 float prismatic=pow(saturate(1-abs(uv.y-.203)*4.13),2.2);
 lift+=prismatic*float3(.046,.132,.104);
 float lobe=pow(saturate(dot(refl,normalize(float3(.389,-.577,.718)))),9);
 float glint=saturate(.1+sunlit*sunlit+.128*column+.23*light);
 lift+=sunC*(.232+.79*frame+.44*screen+.252*cavity)*glint*glint*(.854+.37*lobe);
 lift*=.82+.23*tint*width+.19*light;
 lift*=1-(1-frame)*.43*stripe(q.x+.012,.167)*width;
 col=lerp(col*.672,lift*1.46,illum);
 }else if(style==2){col=lerp(col*1.34,float3(.69,.719,.807),illum*.32);}
 else if(style==3){
 col=float3(.038,.057,.082)*(.66+.341*screen+.31*tint);
 col+=float3(.051,.057,.066)*frame;
 col+=step(.91,tint)*.034*roller;}
 else if(style==4){col=float3(.102,.139,.193)*(.99+.068*light);col+=.044*frame;}
 else if(style==5||style==6){
 float3 pane=lerp(float3(.014,.017,.019),float3(.051,.071,.102),.61*tint+.32*column);
 float interior=step(.85,tint)*stripe(q.x*.63,.28)*stripe(q.y+.134,.117);
 pane+=.064*roller*(.53+.47*light);
 pane+=.23*interior*step(.813,light);
 col=pane*(style==5?.531:1.295)+.0025*frame;
 col*=1-.51*frame;
 }
 col*=streak*reflections;
 albedo=.158*c;em=col;rough=.321;met=.258;envScale=.064;
 if(abs(n.y)>.661){em=c*.341;albedo=c;rough=.74;}
 }
 if(m==62){
 float2 q=seed>.5?float2(.036+.928*uv.x,(4458+1148*(1-uv.y))/8192.):float2(uv.x,(4098+191*(1-uv.y))/8192.);
 float ink=signs.SampleGrad(clampS,q,ddx(q),ddy(q)).r;
 if(seed>.5){albedo=lerp(c,float3(.968,.884,.791),ink);em=.031*c+1.84*ink;}
 else{albedo=lerp(c,float3(.123,.099,.097),ink);em=albedo*.82;}
 rough=.416;
 }

)HLSL")+std::string(R"HLSL(
 if(m==34){albedo=lerp(c,float3(.94,.91,.79),step(.7,uv.y));}
 if(m==35){
 float print=beverage.Sample(wrapS,uv).r;
 float trim=beverage.Sample(wrapS,uv+float2(-.0042,.0067)).r;
 float k=frac(uv.x*2+.44)-.5;
 float v=uv.y;
 float d=k-.63*(v-.481)+.104*sin(v*5.36)+.311;
 float edge=.061+.093*smoothstep(.78,.96,v);
 float flare=smoothstep(edge,.013,abs(d-.14));
 float ribbon=smoothstep(.082,.024,abs(d-.284));
 float3 red=lerp(float3(.23,.0038,.0087),float3(.686,.017,.069),smoothstep(.27,.91,uv.y));
 red=lerp(red,float3(1.224,.328,.215),flare);
 red=lerp(red,float3(.87,.51,.343),ribbon*.77);
 float band=smoothstep(.006,.001,abs(d-.227));
 red+=float3(.41,.138,.057)*band;
 red*=.65+.615*smoothstep(-.31,.39,k);
 red+=float3(.148,.021,.029)*smoothstep(.841,.891,uv.y)*smoothstep(.988,.924,uv.y);
 albedo=lerp(lerp(red,float3(.019,.014,.018),trim),float3(.81,.828,.788),print);
 met=.427-.237*print;rough=.216+.116*print;
 float3 env=probeTex.SampleLevel(clampS,reflect(-normalize(delta),n),1.9).rgb;
 float gleam=pow(saturate(dot(n,normalize(float3(.721,.244,.76)))),24);
 em=(float3(.381,.277,.254)*gleam+.029*env)*(.23+.73*smoothstep(.58,.966,uv.y));
 em+=albedo*(.102+.14*print);
 envScale=.473;
 }
 if(m==59){
 float2 q=p.xz*float2(34.1,4.181);
 float filament=noiseTex.Sample(wrapS,q*3.74).y;
 float fine=sin(dot(p.xz,float2(6219.8,1837.3)));
 float matte=.791+.19*filament+.019*fine;
 albedo=c*float3(.598,.621,.609)*matte;
 rough=.312+.11*filament;met=.74;
 n=normalize(n+.071*(noiseTex.Sample(wrapS,q).gba-.5));
 em=albedo*(.042+.084*saturate(n.y));envScale=.732;
 }
 if(m==56){
 float2 q=mul(float2x2(.941,.338,-.338,.941),p.xz)/float2(.129,.132);
 float2 tile=frac(q);
 float pavement=stripe(q.x,.478)*stripe(q.y,.471);
 float rand=hash(floor(q));
 albedo=c*float3(.049,.078,.092)*(.774+.457*rand)*(.879+.204*ns.x)*(.172+.828*pavement);
 rough=.81;ao=.815;}
 if(m==57){
 float3 xyz=p*float3(5.29,7.16,4.271);
 float2 coord=xyz.xz+xyz.yy*float2(.736,.637);
 float4 grain=noiseTex.Sample(wrapS,coord);
 float4 noise=noiseTex.Sample(wrapS,coord*2.31);
 float grains=(grain.g*.51+.29*noise.g+.2*grain.b);
 float a=lerp(.041,.492,smoothstep(.177,.964,grains));
 albedo=c*float3(.773,.741,.681)*a;
 rough=.642;n=normalize(n+(grain.gba-.5)*.237);
 }
 if(m==60){
 float2 pos=p.xy+p.z*float2(.72,.15);
 float4 pit=scaleTex.Sample(wrapS,pos*1.58);
 float4 patina=noiseTex.Sample(wrapS,pos*3.1);
 float crust=pit.r*(.561+patina.x*.896);
 n=normalize(n+float3((pit.ba-.5)*2.214,.41*patina.x)+.561*(patina.gba-.5));
 albedo=float3(.047,.054,.054)*crust;
 met=.616;ao=.46+.69*crust;envScale=1.143;rough=.285;em=float3(.017,.021,.028)*crust;}
 if(m==36){float4 cast=noiseTex.Sample(wrapS,tile*.554);float4 oxide=noiseTex.Sample(wrapS,tile*5.32);albedo=lerp(float3(.04,.048,.043),float3(.283,.202,.122),smoothstep(.373,.779,cast.r*.71+oxide.r*.29));n=normalize(n+(cast.gba-.5)*.124+(oxide.gba-.5)*.127);met=.697;rough=.272;envScale=1.342;}
 if(m==50||m==51){
 float3 r=reflect(-v,n);
 float f=saturate(dot(v,n));
 float3 reflection=probeTex.SampleLevel(clampS,r,.79+.751*seed).rgb;
 float3 glassTint=lerp(float3(.044,.094,.109),float3(.116,.194,.18),seed);
 float lobe=pow(saturate(dot(r,sun.xyz)),153);
 float fresnel=.127+.81*pow(1-f,3.9);
 if(m==50){
 rough=.149+seed*.125;met=.7;albedo=c*.41;
 float glint=smoothstep(.871,.994,frac(seed*63.189+dot(r,float3(.085,.143,.223))));
 float scatter=.167+.324*step(.49,seed);
 em=reflection*glassTint*(.31+fresnel*4.93)+float3(.837,.946,.964)*(lobe*3.88+glint*3.74*scatter);
 envScale=.59;
 }else{
 rough=.24;met=.23;
 float2 tile=frac(uv*float2(2.1,1.06));
 float dark=step(.896,seed);
 float3 glass=reflection*glassTint*(.45+seed*.246)*(.54+.71*tile.y);
 albedo=glass+.063*glassTint;envScale=.296;
 em=.39*glass+float3(.217,.287,.325)*dark*step(.86,tile.y);
 }
 }
 if(m==52){albedo=c;rough=.539;em=c*.319;}
 if(m==54){
 float2 p=(uv-.5)*float2(1.67,1);
 float spin=atan2(p.x,p.y)+.0345*anim.x;
 float r=length(p);
 float3 flower=(.38+.28*sin(spin*3+float3(0,2,4)))*smoothstep(.45,.346,r+.063*cos(spin*9));
 float3 purple=lerp(float3(.251,.108,.311),float3(.091,.063,.152),saturate(.45+.82*p.y));
 float art=max(smoothstep(.028,.002,abs(p.x-.16*p.y-.11*cos(p.y*7)))*smoothstep(.33,.239,abs(p.y)),smoothstep(.018,.0,abs(p.y+.183))*step(abs(p.x),.417));
 float3 rays=lerp(purple,float3(.019,.021,.046),art);
 float change=smoothstep(195.5,202,anim.x);
 float3 frame=lerp(rays*(1-.8*smoothstep(186,193,anim.x)),float3(.012,.015,.028)+flower*.679,change);
 float rib=stripe((uv.x-.5)*19.459+.5,.032);
 em=.568*frame+.071*rib;albedo=frame*.132+.183*rib;rough=.483;envScale=.368;
 }
 if(m==55){
 float2 u=float2(uv.x*seed,uv.y*12.78);
 float rnd=hash(floor(u));
 float2 q=frac(u);
 float interior=smoothstep(.771,.881,rnd)*smoothstep(.58,.651,q.y);
 float roof=smoothstep(.762,.832,uv.y);
 float2 q2=u*float2(1,1.762);
 float vertical=stripe(u.x+.5,.035);
 float horizontal=stripe(u.y+.5,.018);
 float3 panes=lerp(float3(.011,.026,.034),float3(.108,.188,.236),.174+.705*rnd);
 float3 echo=probeTex.SampleLevel(clampS,reflect(-v,n),1.783).rgb;
 panes*=.626+.29*roof+.094*noiseTex.Sample(wrapS,uv*float2(1,3)).x;
 panes+=float3(.057,.064,.056)*interior+.124*echo;
 if(seed<10)panes=panes*.41+float3(.179,.207,.209)*(.81+.29*q.y);
 float framework=max(max(vertical,horizontal),.61*stripe(q2.y,.017)*roof);
 albedo=lerp(panes,float3(.294,.368,.405),framework);
 em=.671*albedo;rough=.32;envScale=.143;
 }
 if(m==53){rough=.198;met=.871;albedo=c;em=c*.171;envScale=1.417;}
 if(m==39)return float4(float3(.014,.017,.019),1);
 if(!suit){
 layer=(m==10||m==31||m==30)?5:m==47?6:(m==14||m==32||m==51||m==55)?8:(m==15||m==16||m==42)?9:(m==21||m==29||m==22||m==48)?10:(m==38||m==34||m==35||m==59)?11:0;}
 float3 measuredDir=(suit||m==47||m==38)?reflect(-v,n):n;
 int index=surfaceIndex(m,seed,n);
 float2 coordinates=chartCoord(m,uv);
 if(mode.y==8)return float4(coordinates,index/32.,1);
 if(mode.y==7)return recordLight(measuredDir,layer);
 if(mode.y==3){met=0;em=0;rough=.7;albedo=.52;}
 float3 l=sun.xyz;float3 halfv=normalize(v+l);
 float nl=saturate(dot(n,l)),nv=saturate(dot(n,v)),nh=saturate(dot(n,halfv));
 float shadow=vis(p,n);
 float variance=.136*(dot(ddx(n),ddx(n))+dot(ddy(n),ddy(n)));
 rough=sqrt(rough*rough+min(.063,variance));
 float3 f0=lerp(float3(.038,.038,.038),albedo,met);
 float3 F=f0+(1-f0)*pow(1-saturate(dot(v,halfv)),5);
 float a2=rough*rough*rough*rough;
 float den=1+(a2-1)*nh*nh;
 float D=a2/(3.141593*den*den+.00001);
 float k=.125*(rough+1)*(rough+1);
 float G=1/max(.025,4*(nv*(1-k)+k)*(nl*(1-k)+k));
 float3 diffuse=albedo*(1-met);
 float3 col=(diffuse*.3183+F*D*G)*nl*shadow*float3(3.64,3.27,2.96);
 col+=diffuse*lerp(float3(.097,.093,.1),float3(.46,.56,.72),n.y*.5+.5)*ao*(.61+.39*shadow);
 if(rough<.65){
 float3 refl=reflect(-v,n);
 float3 spec=(f0+(.94-f0)*pow(1-nv,4.7))*(1-rough*.74);
 [branch]if(suit){
 float access;
 float3 hdr=silverWorld(p,n,refl,rough,access);
 float shellF=.042+.615*pow(1-nv,5);
 float waist=m==3?smoothstep(.64,.44,uv.y):0;
 float skin=m==27?.82:m==1?.73:m==49?.19:1;
 float3 keyR=normalize(float3(32.8,41.1,17.12)-p);
 float keyA=pow(saturate(dot(keyR,refl)),12.74);
 float keyB=pow(saturate(dot(normalize(float3(-.62,.802,.234)),refl)),25.8);
 float3 windowDir=normalize(float3(13.31,25.87,32.38)-p);
 float skyA=pow(saturate(dot(windowDir,refl)),17.8);
 float3 specularLobe=float3(1,.768,.693)*(keyA*.872+skyA*.295)+float3(.33,.525,.764)*(keyB*.418);
 hdr+=specularLobe*(skin*.698);
 hdr*=lerp(1,.693,(m==1||m==44)?saturate(.6+refl.y*.743):0);
 hdr+=float3(.031,.043,.066)*(.39+.61*skin);
 hdr+=waist*float3(.281,.231,.172)*smoothstep(-.39,.94,refl.x);
 col+=albedo*float3(.073,.072,.065)*lacquer*saturate(.31+.51*refl.y+.51*refl.x);
 float sparkle=pow(saturate(dot(keyR,refl)),188.7)+.68*pow(saturate(dot(windowDir,refl)),217);
 col+=float3(1,.911,.743)*sparkle*skin*(.236+1.22*lacquer)*ao*access;
 float clearcoat=pow(saturate(nh),162.1)*.38+.062;
 col=col*lerp(.583,1,access)+(spec*envScale*access*hdr+shellF*clearcoat*hdr)*ao*(.61+.39*shadow);
 float fr=pow(saturate(nh),341);
 col+=float3(1,.942,.882)*nl*fr*shadow*(.918+1.623*lacquer)*ao;
 }else col+=spec*metalEnv(refl,rough)*ao*envScale*(.68+.32*shadow);
 }
 float3 li=lightPt.xyz-p;
 col+=(albedo+.15)*float3(.028,1,.62)*lightPt.w*(.26+saturate(dot(n,normalize(li))))/(1+.07*dot(li,li));
 col+=em;
 if(mode.y==0){
 col*=gains[min(63,m)].rgb*meter(measuredDir,layer);
 [branch]if((patchCtrl.y>0||patchCtrl.w!=0)&&index!=0)
 col=respond(col,index,coordinates,measuredDir);}
 float fog=1-exp(-settings.z*max(0,dist-8)*(.14+.62*smoothstep(60,285,dist))*(1.25-.48*saturate(p.y*.02)));
 col=lerp(col,float3(.49,.591,.759),fog);
 return float4(col,1);
}
)HLSL")+R"HLSL(
struct Screen{float4 h:SV_Position;float2 uv:TEXCOORD;};
Screen screenVS(uint id:SV_VertexID){Screen a;a.uv=float2((id<<1)&2,id&2);a.h=float4(a.uv.x*2-1,1-a.uv.y*2,1,1);return a;}
// Tileable height field in RGBA8. A/B channels store the tangent-space
// normal, R stores cavity occlusion, G records keratin/flesh variation.
float2 cellSeed(float2 t,float repeat){
 float2 k=frac(t/repeat)*repeat;
 return float2(hash(k+.671),hash(k+51.67));
}
float4 scalesPS(Screen a):SV_Target{
 float2 uv=a.uv;
 float4 w=noiseTex.SampleLevel(wrapS,uv,1);
 float2 drift=float2(w.x,noiseTex.SampleLevel(wrapS,uv+float2(.572,.279),1).x)-.5;
 float2 r=uv+drift*.034;
 float2 p=r*48;
 float2 base=floor(p),sub=frac(p);
 float first=10,second=10,seed=0;
 [unroll] for(int j=-1;j<=1;j++)[unroll]for(int i=-1;i<=1;i++){
 float2 off=float2(i,j),id=cellSeed(base+off,48);
 float2 d=off+.16+.68*id-sub;
 float q=dot(d,d);
 float x=min(first,q);
 second=min(second,max(first,q));
 seed=q<first?id.x:seed;first=x;
 }
 float ridge=sqrt(second)-sqrt(first);
 float edge=smoothstep(.012,.195,ridge);
 float broad=noiseTex.SampleLevel(wrapS,r*float2(2,6),0).r;
 float worn=noiseTex.SampleLevel(wrapS,r*float2(5,13)+drift*.15,0).r;
 float fine=noiseTex.SampleLevel(wrapS,uv*22,0).r;
 float crack=smoothstep(.005,.064,abs(worn-.494));
 float wrinkle=saturate(abs(broad-.44)*8.7);
 float fray=abs(worn-.541);
 float split=1-exp2(-78*fray);
 float height=.196*edge*(1-.5*first)+.13*seed+.126*crack+.249*wrinkle+.57*broad+.123*fine+.078*split;
 float2 slope=float2(ddx(height),ddy(height))*3.7;
 float cavity=saturate(.125+.16*seed+.21*edge+.207*crack+.242*wrinkle+.14*split);
 return float4(cavity,saturate(.29*seed+.46*broad+.25*fine),.5+.5*normalize(float3(slope,1)).xy);
}
// Panoramic reflection probe. A ray intersects a ring of box buildings;
// no photographic environment maps are loaded.
float4 probePS(Screen a):SV_Target{
 float2 uv=a.uv*2-1;
 uint face=(uint)eye.w;
 float3 d=normalize(face==0?float3(1,-uv.y,-uv.x):face==1?float3(-1,-uv.y,uv.x):
 face==2?float3(uv.x,1,uv.y):face==3?float3(uv.x,-1,-uv.y):
 face==4?float3(uv.x,-uv.y,1):float3(-uv.x,-uv.y,-1));
 float3 origin=float3(0,21,0);
 float3 inv=1/(d+.000001);
 float floorDist=d.y<0?-21*inv.y:10000;
 float depth=floorDist;
 float3 n=float3(0,1,0);
 float seed=0;
 [loop]for(int i=0;i<32;i++){
 float angle=.19634954*(i+.18);
 float baseRadius=48+32*hash(float2(i,3));
 float h=13+58*hash(float2(i,5));
 float3 center=float3(cos(angle)*baseRadius,h*.5,sin(angle)*baseRadius);
 float3 box=float3(7+hash(float2(i,7))*6,h*.5,6+hash(float2(i,2))*6);
 float3 ta=(center-box-origin)*inv,tb=(center+box-origin)*inv;
 float3 lo=min(ta,tb),hi=max(ta,tb);
 float minD=max(max(lo.x,lo.y),lo.z),maxD=min(min(hi.x,hi.y),hi.z);
 if(minD>0&&minD<=maxD&&minD<depth){
 depth=minD;
 n=-sign(d)*step(minD.xxx,lo);seed=float(i+1);}
 }
 float3 p=origin+depth*d;
 float3 color=lerp(float3(.821,.925,1.19),float3(.145,.312,.592),sqrt(saturate(d.y)));
 color+=float3(1.15,1.04,.84)*pow(saturate(dot(d,normalize(float3(.82,.416,-.24)))),39);
 if(depth<999){
 if(seed>0){
 float2 q=float2(n.x==0?p.x:p.z,p.y)/float2(1.612,3.2);
 float rnd=hash(floor(q)+seed);
 float row=hash(float2(floor(q.y),seed));
 float glass=(1-step(.433,abs(frac(q.x)-.5)))*(1-step(.33,abs(frac(q.y)-.57)));
 float3 pane=lerp(float3(.011,.023,.036),float3(.23,.328,.433),frac(.497*rnd+.72*row));
 pane+=step(.927,rnd)*float3(.823,.685,.51);
 color=lerp(float3(.32,.346,.371)*(.32+.72*hash(float2(seed,.38))),pane,glass);
 color*=.58+1.45*saturate(dot(n,normalize(float3(.72,.51,-.51))));
 if(hash(float2(seed,6))>.71&&p.y>5&&p.y<11&&abs(frac(q.x*.138)-.5)<.32)
 color=lerp(float3(.077,.11,.24),float3(.511,.039,.051),row)*(.74+1.34*step(.6,rnd));}
 else{
 float road=hash(floor(p.xz*.89));
 color=float3(.049,.058,.078)*(.54+.434*road);
 if(abs(p.x)<6&&abs(p.z)<6&&frac(p.x*.41)>.54)color+=.19;
 }}
 return float4(color,1);
}

)HLSL"+std::string(R"HLSL(
float4 skyPS(Screen a):SV_Target{
 if(anim.z>0){
 if(anim.z<3.5)return float4(0,0,0,1);
 float2 xy=(a.uv-.5)*float2(1.777778,1);
 float3 lens=0;
 [unroll]for(int i=0;i<24;i++){
 float2 q=(xy-profile[i].xy)*profile[i].zw;
 lens+=optical[i].rgb*exp2(-dot(q,q));}
 float gain=smoothstep(3566,3596,anim.x)*(1-smoothstep(3796,3845,anim.x));
 [unroll]for(int j=0;j<6;j++){
 float y=.006+.0081*j+.0034*sin(j*7.14);
 float w=.36+.64*hash(float2(floor(xy.x*6+j*.6),j+.41));
 float streak=exp2(-abs(xy.y-y)*591)*smoothstep(-.51,.31,xy.x);
 lens+=gain*streak*w*float3(.104,.197,.283);}
 return float4(saturate(lens),1);}
 if(mode.y==6)return float4(.984375,0,0,1);
 if(mode.y==1||mode.y==4||mode.y==5)return float4(.003,.012,.017,1);
 float2 q=a.uv*float2(2,-2)+float2(-1,1)-settings.xy;
 float3 r=normalize(direction.xyz+rightV.xyz*q.x/rightV.w+upV.xyz*q.y/upV.w);
 if(mode.y==8)return float4(.5,.5,31./32.,1);
 if(mode.y==7)return recordLight(r,7);
 float3 color=sky(r)*(mode.y==0?gains[63].rgb*meter(r,7):float3(1,1,1));
 if(mode.y==0)color=respond(color,31,.5,r);
 if(anim.x>=90&&anim.x<209){
 color+=float3(.633,.793,.973)*pow(saturate(dot(r,sun.xyz)),18)*smoothstep(182,106,anim.x);
 float2 directionXY=float2(dot(sun.xyz,rightV.xyz)*rightV.w,dot(sun.xyz,upV.xyz)*upV.w);
 float2 c=directionXY/max(.001,dot(direction.xyz,sun.xyz));
 float2 p1=(q-c*.13)*float2(1.77778,1);
 float2 p2=(q+c*.54)*float2(1.77778,1);
 color+=float3(.13,.18,.24)*(pow(saturate(1-dot(p1,p1)*351),1.1)+.72*pow(saturate(1-dot(p2,p2)*211),3))*smoothstep(1.65,.93,length(c));}
 return float4(color,1);
}
float3 linearPoint(int2 ij){
 int2 pixel=clamp(ij,0,int2(res.xy*mode.zw)-1);
 float d=.06/(1.00006-depthTex.Load(int3(pixel,0)));
 float2 ray=((pixel+.5)*res.zw/res.xy*float2(2,-2)+float2(-1,1)-settings.xy)/float2(rightV.w,upV.w);
 return float3(ray,1)*d;
}
float ambientPS(Screen a):SV_Target{
 int2 xy=int2(a.uv*res.xy*mode.zw);
 float3 p=linearPoint(xy);
 if(p.z>175)return 1;
 float3 x1=linearPoint(xy+int2(1,0))-p,x2=p-linearPoint(xy-int2(1,0));
 float3 y1=linearPoint(xy+int2(0,1))-p,y2=p-linearPoint(xy-int2(0,1));
 float3 x=abs(x1.z)<abs(x2.z)?x1:x2,y=abs(y1.z)<abs(y2.z)?y1:y2;
 float3 n=cross(x,y);n*=rsqrt(dot(n,n)+1e-15);
 float scale=clamp(.063*p.z,.014,2.4);
 float radius=clamp(.5*upV.w*mode.w*res.y*scale/p.z,3,67);
 float angle=hash(floor(a.h.xy))*6.28319;
 float2 ray=float2(sin(angle),cos(angle));
 float sum=0;
 [unroll]for(int j=0;j<10;j++){
 float3 d=linearPoint(xy+int2(round(ray*(2+.0095*radius*(1+j)*(1+j)))))-p;
 float r2=dot(d,d);
 sum+=saturate(dot(n,d)*rsqrt(r2+1e-10)-.064)*saturate(1-r2/(scale*scale));
 ray=mul(float2x2(-.7374,-.6755,.6755,-.7374),ray);}
 return 1-min(.61,sum*.188);
}
// Depth-aware resolve of quarter-size premultiplied atmospheric scattering.
float4 upsampleFog(float2 uv){
 float2 extent=ceil(mode.zw*.25);
 float2 center=uv*extent-.5;
 int2 ij=int2(floor(center));
 float2 fracQ=frac(center);
 int2 hi=int2(mode.zw*res.xy)-1;
 float depthC=1.00006-depthTex.Load(int3(min(hi,int2(uv*mode.zw*res.xy)),0));
 float total=0,best=0,behind=0;
 float4 accum=0;
 [unroll] for(int j=0;j<=1;j++)[unroll]for(int k=0;k<=1;k++){
 int2 sm=clamp(ij+int2(k,j),0,int2(extent)-1);
 int2 pixel=min(hi,int2((sm+.5)*mode.zw*res.xy/extent));
 float depthQ=1.00006-depthTex.Load(int3(pixel,0));
 float f=1/(1+34*abs(depthQ-depthC)/max(depthQ,depthC));
 float w=(k?fracQ.x:1-fracQ.x)*(j?fracQ.y:1-fracQ.y)*f*f;
 total+=w;accum+=w*particles.Load(int3(sm,0));
 best=max(best,f);behind=max(behind,depthQ);
 }
 float keep=behind>=depthC?1:smoothstep(.045,.27,best);
 return keep*accum/max(total,.000001);
}
float3 composite(float2 uv){float3 base=sceneTex.SampleLevel(clampS,min(uv*res.xy,res.xy-.5*res.zw),0).rgb;
 if(grade[0].w>.5){float2 d=res.zw;float ao=aoTex.SampleLevel(clampS,uv+d,0)+aoTex.SampleLevel(clampS,uv-d,0);base*=.5*ao;}
 if(mode.x>.5){float4 fog=upsampleFog(uv);base=base*(1-fog.a)+fog.rgb;}return base;}
float4 brightPS(Screen a):SV_Target{
 float3 c=composite(a.uv);float3 x=max(0,c-.914);return float4(x/(1+.299*x),1);
}
float3 film(float3 x){return saturate((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14));}
float3 edgeAA(float3 c,float2 uv){
 float2 d=res.zw/res.xy;
 float2 p=uv*res.xy;
 float2 dd=res.zw*.68;
 float3 a=sceneTex.SampleLevel(clampS,min(p+float2(dd.x,dd.y),res.xy-.5*res.zw),0).rgb;
 float3 b=sceneTex.SampleLevel(clampS,p-float2(dd.x,dd.y),0).rgb;
 float3 e=sceneTex.SampleLevel(clampS,min(p+float2(dd.x,-dd.y),res.xy-.5*res.zw),0).rgb;
 float3 f=sceneTex.SampleLevel(clampS,min(p+float2(-dd.x,dd.y),res.xy-.5*res.zw),0).rgb;
 float3 weights=float3(.2126,.7152,.0722);
 float4 y=float4(dot(a,weights),dot(b,weights),dot(e,weights),dot(f,weights));
 float hi=max(max(y.x,y.y),max(y.z,y.w)),lo=min(min(y.x,y.y),min(y.z,y.w));
 float amount=smoothstep(.064,.48,(hi-lo)/(hi+.13));
 float2 strength=1/(abs(y.xz-y.yw)+.032);
 float3 blur=.5*((a+b)*strength.x+(e+f)*strength.y)/(strength.x+strength.y);
 return lerp(c,blur,.447*amount);
}
float3 lensBlur(float2 uv,float3 col){
 if(optics.y<.00001)return col;
 float2 extent=mode.zw*res.xy;
 float dc=1.00006-depthTex.Load(int3(min(int2(uv*extent),int2(extent)-1),0));
 float rho=clamp(1-optics.x*dc/.06,-1.48,1);
 float size=abs(rho)*optics.y;
 if(size*mode.w<.73)return col;
 float angle=hash(floor(uv*mode.zw))*.919;
 float2 dir=float2(cos(angle),sin(angle));
 float3 sum=col;
 float count=1;
 [unroll]for(int i=0;i<12;i++){
 float2 coord=saturate(uv+dir*float2(.5625,1)*size*sqrt((i+.59)/12));
 float depth=1.00006-depthTex.Load(int3(min(int2(coord*extent),int2(extent)-1),0));
 float w=1-.97*smoothstep(.071,.29,(depth-dc)/max(dc,.00001));
 sum+=sceneTex.SampleLevel(clampS,min(coord*res.xy,res.xy-.5*res.zw),0).rgb*w;
 count+=w;dir=mul(float2x2(-.7374,-.6755,.6755,-.7374),dir);}
 return lerp(col,sum/count,smoothstep(.73,1.51,size*mode.w));
}
// Radiance has already been low-pass filtered by the lens or the glow
// threshold. Integrate this part in a smaller domain, retain full resolution
// depth and edge coverage for the in-focus image.
float4 diffusionPS(Screen a):SV_Target{
 float3 energy=0;
 [unroll]for(int i=0;i<12;i++){
 float theta=i*2.39996;
 float2 o=float2(cos(theta)*.5625,sin(theta))*(.00173+i*.00158);
 energy+=bloomTex.SampleLevel(clampS,a.uv+o,0).rgb;}
 return float4(energy/12,1);
}
float4 aperturePS(Screen a):SV_Target{
 float2 uv=a.uv;
 float3 base=sceneTex.SampleLevel(clampS,min(uv*res.xy,res.xy-.5*res.zw),0).rgb;
 return float4(lensBlur(uv,base),1);
}
float3 reconstructLens(float2 uv,float3 sharp){
 if(optics.z<.5)return lensBlur(uv,sharp);
 float2 extent=mode.zw*res.xy;
 float dc=1.00006-depthTex.Load(int3(min(int2(uv*extent),int2(extent)-1),0));
 float diameter=abs(clamp(1-optics.x*dc/.06,-1.48,1))*optics.y*mode.w;
 float3 soft=defocusTex.SampleLevel(clampS,uv,0).rgb;
 // No blurred colour leaks across a nearby in-focus silhouette.
 float delta=abs(dot(soft-sharp,float3(.213,.715,.072)));
 float edge=smoothstep(.092,.41,delta)*(1-smoothstep(1.2,3.3,diameter));
 return lerp(sharp,soft,smoothstep(.89,2.23,diameter)*(1-edge));
}
float3 response(float3 x){
 float3 value=grade[0].rgb;
 [unroll]for(int j=0;j<6;j++){
 float a=j==0?0:grade[j].w,b=grade[j+1].w;
 value+=(grade[j+1].rgb-grade[j].rgb)*saturate((x-a)/(b-a));}
 return value;}
float4 finalPS(Screen a):SV_Target{
 if(mode.y==8){float3 q=sceneTex.Load(int3(int2(a.h.xy),0)).rgb;return float4(q.rg,round(q.b*32)/255.,1);}
 if(mode.y==7){float3 q=sceneTex.Load(int3(int2(a.h.xy),0)).rgb;return float4(q.rg,round(q.b*16)/255.,1);}
 if(mode.y==6)return float4(round(sceneTex.Load(int3(int2(a.h.xy),0)).r*64)/255.,0,0,1);
 float2 uv=a.uv;float2 p=uv-.5;
 float3 c=composite(uv);
 if(anim.z>3.5&&mode.y==0)return float4(saturate(c+(hash(a.h.xy)-.5)*.0048),1);
 if(mode.y==0&&anim.z==0){float3 base=sceneTex.SampleLevel(clampS,min(uv*res.xy,res.xy-.5*res.zw),0).rgb;
 float3 smoothed=reconstructLens(uv,edgeAA(base,uv));c=max(0,c+(smoothed-base)*saturate(1-abs(dot(base-c,float3(.3,.5,.2)))*3));}
 if(mode.y==0){
 c+=bloomTex.SampleLevel(clampS,uv,0).rgb*.39;
 if(flare.w>0){
 float2 d=(a.uv-flare.xy)*float2(1.77778,1);
 float dd=dot(d,d);
 float streak=exp2(-abs(d.y)*1134-abs(d.x)*22);
 float wedge=exp2(-abs(d.x+.23*d.y)*620-abs(d.y)*38);
 float halo=.164*exp2(-dd*4.51)+.109*exp2(-dd*37);
 float prism=max(0,1-abs(length(d)-.076)*175);
 float3 color=float3(.836,.914,1.14)*halo+float3(1,.873,.791)*(.23*streak+.19*wedge+2.72*exp2(-dd*17201)+.034*prism);
 float2 filmG=(a.uv-.5)*float2(1.77778,1)+.514*(flare.xy-.5)*float2(1.77778,1);
 color+=float3(.0086,.014,.022)*exp2(-dot(filmG,filmG)*81);
 c+=flare.w*color;
 }
 float3 warm=float3(1,.982,.94);
 c=film(max(0,c-.003)*settings.w*warm*(1-.68*dot(p,p))*.81);if(anim.z==0)c=c*.948+float3(.0035,.0065,.0105);
 }else c=saturate(c);
 float2 seedUV=a.h.xy+floor(anim.x); float grain=(lerp(hash(seedUV),hash(seedUV+1),smoothstep(0,1,frac(anim.x)))-.5)*.009;
 float3 display=pow(c,1/2.2);if(mode.y==0&&anim.z==0)display=response(display);return float4(saturate(display+grain)*anim.w,1);
}
)HLSL");
const char *program=shaderSource.c_str();