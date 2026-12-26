#pragma once
#include "geometry.h"
#include "lettering.h"
#include "drink.h"
struct Props{
 Batch&b;Lettering pen;PullTab cap{b};
 int barkMesh,canopyMesh;
 // Sparse late-season tree. All forks and petioles are generated once. Only
 // the two transforms need to move when the pressure wave arrives.
 void buildTree(){
 struct Twig{V p,d;float r;int n;};
 vector<Twig> stack;
 vector<V> tips;
 auto place=[&](V a,V v,float r,int level){stack.push_back({a,v,r,level});};
 barkMesh=b.start("zelkova trunk and tapered forks");
 place({0,-.19f,0},{.093f,2.13f,.147f},.194f,8);
 for(int j=0;j<7;j++){
 float a=j*2.399963f;
 place({.085f,1.51f+j*.057f,.142f},{.981f*cosf(a),1.24f+noise(23*j+2)*.663f,.972f*sinf(a)},.106f,6);}
 int seed=93;
 auto rnd=[&](){return noise((++seed)*79u);};
 while(stack.size()){
 auto w=stack.back();stack.pop_back();
 V q=w.p+w.d;
 T t=axis(w.p,q);
 float L=len(w.d);
 float rEnd=w.r*(.608f+.166f*rnd());
 b.grid(w.n>4?9:4,1,[&](float u,float v){
 float r=mix(w.r,rEnd,v);
 return t({sinf(2*PI*u)*r,(L+w.r)*v-.53f*w.r,cosf(2*PI*u)*r});},true);
 if(w.n>0)for(int k=0;k<(w.n>6?1:2);k++){
 float a=(rnd()+k*.47f)*2*PI;
 float g=(.102f+(k?.751f:.384f)*rnd());
 V d=t.rot({g*cosf(a),1.f,g*sinf(a)})+Y*(.098f+rnd()*.148f);
 place(q,unit(d)*(L*(.632f+rnd()*.252f)),rEnd*(k?.853f:1.02f),w.n-1);
 }else tips.push_back(q);
 }
 b.end();
 canopyMesh=b.start("handfuls of lanceolate leaves");
 for(V tip:tips){
 for(int j=0;j<33;j++){
 V p=tip+V{rnd()-.5f,rnd()-.5f,rnd()-.5f}*.55f;
 V n=unit(V{rnd()-.5f,rnd()-.434f,rnd()-.5f});
 V a=unit(cross(n,Z)),d=unit(cross(a,n));
 float m=.047f+rnd()*.06f;
 b.grid(1,1,[&](float u,float v){return p+m*(a*(u+v-1)*.444f+d*(u-v));});
 }}
 b.end();
 }
 void zelkova(T t,float gust){
 b.put(barkMesh,t,Bark);
 b.put(canopyMesh,t*rz(gust*.57f)*rx(gust*1.86f),Leaves,{.938f,1,.853f});}
 int leaves,drink,truck,canineBody,wing,leg;
 Props(Batch&b):b(b),pen{b}{
 buildTree();
 leaves=b.start("branch leaves");
 // Tapered diamond leaves built on tangents to a roughly ellipsoidal crown.
 for(int j=0;j<359;j++){
 float a=2.39996f*j, y=noise(j+127)*2-1;
 float r=sqrtf(max(0.f,1-y*y)),size=.056f+.087f*noise(78*j+981);
 V d={r*sinf(a),y,r*cosf(a)};
 V p=d*(.33f+.87f*powf(noise(j+317),.466f));
 V wind=unit(V{noise(95*j+1)-.5f,.46f,noise(434*j+4)-.5f});
 V e=unit(cross(wind,d)),h=unit(cross(e,d))+.47f*d;
 b.grid(1,1,[&](float u,float v){return p+size*(e*(u+v-1)*.68f+h*(u-v)*1.39f);});
 }b.end();
 drink=b.loft("aluminum drink can",96,{{0,{.84f,.84f}},{.026f,{.9f,.9f}},{.067f,{1,1}},{.871f,{1,1}},{.922f,{.971f,.971f}},{.959f,{.88f,.88f}},{.981f,{.881f,.881f}},{1,{.868f,.868f}}},78);
 canineBody=b.ellipsoid("bronze torso",34,30,[](V p){return V{p.x*(.945f-.14f*p.y),p.y,p.z+.37f*p.y};});
 leg=b.loft("statue leg",18,{{0,{1.1f,1.16f}},{.16f,{.83f,.95f}},{.63f,{.86f,.94f}},{1,{1.355f,1.2f}}},17);
 truck=b.lathe("rounded bus chassis",28,8,[](float x,float z,float t){
 float k=t==0||t==1?0:1;float y=clamp((t-.5f)*2.57f,-1.f,1.f);
 return V{copysignf(powf(abs(x),.22f),x)*k,y,copysignf(powf(abs(z),.22f),z)*k};});
 wing=b.start("primary feathers");b.grid(11,5,[](float u,float v){
 return V{u*(1-.11f*v),.09f*sinf(4*u)-.048f*v,.17f*v-.25f*u*u-.097f*sinf(u*3.14f)+.021f*sinf(44*u)*v};});b.end();
 }
 void soda(T t){
 b.put(drink,t*sc({.0325f,.128f,.0325f}),Can);
 cap.draw(b,t);
 }
 void dog(T t,bool can=true){
 b.cube(t,{0,.099f,0},{1.32f,.198f,1.15f},Rock,{.71f,.76f,.67f});
 b.cube(t,{0,.582f,0},{1.09f,.823f,.938f},Rock,{.65f,.62f,.596f});
 b.cube(t,{-.028f,.94f,-.063f},{1.163f,.129f,1.02f},Stone,{.648f,.721f,.691f});
 b.cube(t,{0,.613f,.475f},{.14f,.51f,.023f},Dog);
 for(int j=0;j<5;j++)b.cube(t,{0,.745f-j*.069f,.492f},{.071f,.011f,.004f},Metal);
 b.cube(t,{-.064f,1.082f,-.032f},{.856f,.159f,.823f},CastBase);
 b.cube(t,{-.064f,1.165f,-.032f},{.844f,.018f,.804f},Dog);
 b.oval(t,{-.032f,1.143f,-.043f},{.391f,.047f,.361f},Dog);
 for(int j=0;j<21;j++){
 float x=j*.0398f-.451f;
 b.blob(t,{x,1.144f,.372f},{.031f,.02f+.009f*noise(323+j),.013f},CastBase);}
 T a=t*tr({.009f,1.166f,-.091f})*ry(18);
 b.put(canineBody,a*tr({0,.364f,0})*sc({.175f,.414f,.245f}),Dog);
 b.oval(a,{0,.562f,.115f},{.174f,.259f,.182f},Dog);
 b.oval(a,{0,.733f,.149f},{.138f,.239f,.15f},Dog);
 b.oval(a,{0,.86f,.199f},{.141f,.151f,.171f},Dog);
 b.limb(a,{0,.86f,.245f},{0,.86f,.461f},.092f,.086f,Dog);
 b.oval(a,{0,.882f,.438f},{.066f,.044f,.047f},Black);
 b.oval(a,{0,.797f,.345f},{.074f,.036f,.101f},Dog);
 b.put(b.torus,a*tr({0,.676f,.134f})*rx(97)*sc({.15f,.158f,.109f}),Metal,{.18f,.15f,.13f});
 for(float side:{-1.f,1.f}){
 b.oval(a,{side*.151f,.173f,-.111f},{.129f,.205f,.183f},Dog);
 b.oval(a,{side*.18f,.048f,.022f},{.089f,.054f,.147f},Dog);
 V toe={side*.136f,.019f,.301f};
 V shoulder={side*.123f,.516f,.155f};
 b.put(leg,a*axis(toe,shoulder)*sc({.056f,len(toe-shoulder),.062f}),Dog);
 b.oval(a,{side*.131f,.457f,.164f},{.083f,.137f,.094f},Dog);
 b.oval(a,toe+Z*.039f,{.075f,.048f,.104f},Dog);
 for(int i=-1;i<2;i++)b.blob(a,toe+V{i*.038f,.006f,.109f},{.028f,.037f,.036f},Dog);
 b.blob(a,{side*.096f,.894f,.31f},{.017f,.016f,.013f},Black);
 b.limb(a,{side*.064f,.926f,.333f},{side*.132f,.913f,.228f},.021f,.019f,Dog);
 V ear={side*.122f,side>0?1.046f:1.089f,side>0?.198f:.143f};
 b.thorn(a,{side*.081f,.938f,.146f},ear,.068f,Dog);}
 b.put(b.torus,a*tr({-.025f,.161f,-.294f})*ry(32)*sc({.157f,.128f,.713f}),Dog);
 if(can)soda(t*tr({.471f,1.0074f,.361f})*ry(-2));}
 void tree(T t,int seed,int quality=1){
 b.rod(t,{0,-.28f,0},{.1f,3.72f,.28f},.177f,Bark);
 for(int j=0;j<7;j++){
 float a=(j*2.399f+.2f*seed);
 V d={sinf(a),0,cosf(a)};
 V p=Y*(1.94f+.28f*j);V q=p+Y*(1.56f+noise(seed+j))+d*(.61f+noise(seed+3*j));
 b.rod(t,p,q,.084f,Bark);
 for(int m=0;m<(quality?4:2);m++){
 float v=a+.86f*(m-1.5f);V z=q+V{sinf(v),.81f+noise(j+seed+m),cosf(v)}*1.4f;
 b.rod(t,q,z,.037f,Bark);
 float fill=.45f+.91f*noise(m+j+seed);
 b.put(b.ragged,t*tr(z)*sc({.724f,.548f,.702f}),Leaves,white*fill*.74f);
 if(quality)b.put(leaves,t*tr(z)*ry(42.f*j+13.f*m)*sc({1.36f,1.14f,1.47f}),Leaves,white*fill);
 if(quality>1){
 for(int k=0;k<3;k++){
 float u=v+2.02f*k;
 V end=z+V{sinf(u),.53f+noise(k+seed),cosf(u)}*.88f;
 b.rod(t,z,end,.018f,Bark);
 }
 b.put(leaves,t*tr(z+.27f*d)*ry(34.f*m+15.f*j)*sc({1.08f,.96f,1.12f}),Leaves,white*(.725f+noise(j+seed+m+2)));
 }}}}
 void rail(V center,V direction,float bank,float scaleFactor=1){
 V x=unit(direction),z=unit(cross(x,Y)),y=cross(z,x);
 if(len(z)<.01f)return;
 T t=T{x,y,z,center}*rx(bank)*scale(scaleFactor);
 b.put(truck,t*sc({8.85f,1.41f,1.33f}),Metal,{1.52f,1.46f,1.414f});
 b.cube(t,{0,1.39f,0},{17.53f,.173f,2.42f},Metal);
 b.cube(t,{0,-1.44f,0},{16.87f,.52f,2.26f},Black);
 for(float side:{-1.f,1.f}){
 T wall=t*ry(side>0?0:180);
 b.cube(wall,{0,0,1.326f},{17.46f,2.59f,.052f},Metal,{1.76f,1.822f,1.876f});
 b.cube(wall,{0,-.468f,1.36f},{17.48f,.247f,.076f},Car,{.47f,.023f,.048f});
 b.cube(wall,{0,-.71f,1.36f},{17.48f,.139f,.073f},Car,{.013f,.12f,.31f});
 for(int j=-5;j<=5;j++){
 float wx=1.516f*j;
 if(j%3==0){
 b.cube(wall,{wx,-.124f,1.412f},{1.321f,2.24f,.055f},Metal,{1.13f,1.16f,1.21f});
 for(float k:{-1.f,1.f})b.cube(wall,{wx+k*.321f,.361f,1.45f},{.417f,.85f,.066f},Car,{.019f,.032f,.041f});}
 else b.cube(wall,{wx,.323f,1.398f},{1.27f,1.024f,.076f},Car,{.022f,.047f,.069f});}
 b.cube(wall,{8.877f,-.035f,0},{.174f,2.21f,1.15f},Black);
 b.cube(wall,{5.98f,-1.74f,0},{2.57f,.483f,2.63f},Plain,{.029f,.026f,.024f});
 b.cube(wall,{4.719f,1.596f,0},{3.76f,.349f,1.827f},Metal);
 for(int j=-6;j<=6;j++)b.cube(wall,{4.719f+j*.237f,1.782f,0},{.151f,.055f,1.64f},Black);
 for(float d:{-1.f,1.f})for(float k:{-1.f,1.f})b.oval(wall,{5.98f+d*.943f,-1.815f,k*1.211f},{.419f,.427f,.153f},Metal);}
 }
 void bird(T t,float phase){
 b.blob(t,{},{.061f,.071f,.17f},Fabric,{.171f,.185f,.211f});
 b.blob(t,{0,.067f,.114f},{.048f,.052f,.059f},Fabric,{.058f,.068f,.081f});
 b.thorn(t,{0,.071f,.141f},{0,.058f,.21f},.019f,Plain,{.186f,.128f,.031f});
 b.cube(t,{0,0,-.172f},{.136f,.016f,.151f},Fabric,{.108f,.11f,.118f});
 for(float side:{-1.f,1.f}){
 T r=t*tr({0,0,-.059f})*rz(side*(sinf(phase)*61+8))*sc({side*.373f,1,1});
 b.put(wing,r,Fabric,{.314f,.324f,.381f});}}
 void bus(T t,bool train=false){
 V body=train?V{.031f,.199f,.083f}:V{.064f,.192f,.149f};
 float d=train?1.38f:1.18f,w=train?7.68f:5.08f,h=train?3.18f:2.75f;
 b.put(truck,t*tr({0,.43f+h*.5f,0})*sc({w,h*.5f,d}),Car,body);
 b.cube(t,{0,h+.43f,0},{2*w-.17f,.146f,2*d-.22f},Car,{.57f,.548f,.48f});
 b.cube(t,{0,h+.61f,0},{w*.79f,.257f,1.47f},Concrete,{.39f,.38f,.33f});
 for(float s:{-1.f,1.f}){
 b.cube(t,{0,1.01f,s*d},{w*1.95f,.15f,.09f},Plain,{.74f,.66f,.514f});
 b.cube(t,{s*w,2.06f,0},{.047f,1.29f,d*1.81f},Car,{.017f,.04f,.054f});
 b.cube(t,{s*w,h+.157f,0},{.077f,.31f,d*1.36f},Black);
 int count=train?11:8;
 for(int i=0;i<count;i++){
 float x=(i-(count-1)*.5f)*w*1.86f/count;
 b.cube(t,{x,2.075f,s*d},{w*1.64f/count,1.11f,.044f},Car,{.021f,.053f,.068f});
 if(i%3!=0)b.blob(t,{x-.27f,1.82f,s*(d+.032f)},{.143f,.239f,.041f},Black);}
 for(int j:{-1,1})b.cube(t,{s*w,.92f,j*.78f},{.12f,.21f,.34f},Light,{1,.79f,.52f});
 for(float x:{-.64f,.64f}){
 T wheel=t*tr({w*x,.454f,d*s})*rx(90);
 b.blob(wheel,{},{.491f,.16f,.491f},Black);
 b.blob(wheel,{0,s*.106f,0},{.29f,.099f,.29f},Metal);}
 }
 if(!train)pen.print(t*tr({0,1.245f,d+.039f}),"SHIBUYA",1.88f,1.39f,Plain,{.816f,.814f,.693f});
 else for(int k:{-1,1}){T door=t*tr({4.69f*k,0,d+.044f});
 b.cube(door,{0,1.68f,0},{1.71f,2.41f,.066f},Car,body);
 for(float s:{-1.f,1.f})b.cube(door,{s*.397f,2.076f,.043f},{.523f,.77f,.044f},Car,{.024f,.048f,.067f});}
 }
 void car(T t,int id){
 constexpr V c[]={{.409f,.417f,.41f},{.02f,.025f,.04f},{.023f,.037f,.062f},{.38f,.013f,.019f},{.034f,.039f,.048f},{.68f,.66f,.6f}};
 V col=c[abs(id)%6];
 b.put(truck,t*tr({0,.64f,0})*sc({2.21f,.364f,.891f}),Car,col);
 b.put(truck,t*tr({.13f,1.14f,0})*sc({1.28f,.379f,.811f}),Car,{.019f,.031f,.052f});
 b.cube(t,{.13f,1.512f,0},{2.26f,.087f,1.53f},Car,col);
 b.cube(t,{0,1.235f,0},{.148f,.525f,1.656f},Car,col);
 for(int side:{-1,1})for(int x:{-1,1}){
 b.blob(t,{x*1.47f,.323f,side*.856f},{.32f,.329f,.128f},Black);
 b.blob(t,{x*1.47f,.323f,side*.928f},{.217f,.214f,.079f},Metal);
 b.cube(t,{2.187f*x,.783f,.595f*side},{.077f,.126f,.315f},Light,x>0?V{.68f,.61f,.42f}:V{.29f,.002f,.006f});}
 }
 void signal(T t,float f){
 b.rod(t,{.51f,-3.51f,0},{.51f,2.21f,0},.062f,Black);
 b.rod(t,{.51f,.39f,0},{0,.61f,0},.047f,Black);
 b.cube(t,{},{.461f,.921f,.198f},Black);
 b.cube(t,{0,.528f,0},{.199f,.138f,.182f},Black);
 bool walk=f>=338;
 for(int j=0;j<2;j++){
 T a=t*tr({0,j?-.219f:.219f,.101f});
 b.cube(a,{},{.389f,.393f,.028f},Plain,{.015f,.014f,.018f});
 b.cube(a,{0,.198f,.063f},{.423f,.038f,.134f},Black);
 V col=j?V{.048f,.674f,.445f}:V{.92f,.019f,.03f};
 bool active=walk==bool(j);
 for(int y=0;y<18;y++)for(int x=0;x<16;x++){
 float q=x-7.5f,h=8.5f-y;
 bool on=(q*q+(h-6)*(h-6)<3.5f)||(abs(q)<1.81f&&h<4.85f&&h>-1.47f);
 for(int side:{-1,1}){
 on|=h<=-1&&abs(q-side*(1.14f-(j?.59f:.14f)*h))<.92f;
 on|=h<=4&&h>-2&&abs(q-side*(2.28f-(j?.6f:.274f)*(h-3)))<.65f;}
 if(on||y%2==0&&x%2==0)
 b.cube(a,{q*.019f,h*.019f,.019f},{.0093f,.0093f,.008f},active&&on?Light:Plain,active&&on?col:V{.079f,.084f,.093f});
 }}
 }
 void pole(T t){
 b.rod(t,{0,0,0},{0,6.12f,0},.109f,Metal,{.35f,.35f,.35f});
 b.rod(t,{0,5.78f,0},{-4.3f,5.78f,0},.07f,Metal);
 b.cube(t,{-3.34f,5.77f,.075f},{1.49f,.492f,.379f},Black);
 for(int j=0;j<3;j++)b.blob(t,{-3.81f+j*.46f,5.765f,.275f},{.172f,.172f,.054f},j==2?Light:Plain,j==2?V{.52f,.014f,.017f}:V{.018f,.054f,.038f});
 b.cube(t,{-1.43f,5.811f,.073f},{1.34f,.412f,.049f},Plain,{.704f,.746f,.78f});
 pen.print(t*tr({-1.43f,5.836f,.103f}),"SHIBUYA",1.12f,1.32f,Plain,{.018f,.062f,.221f});
 }
};
