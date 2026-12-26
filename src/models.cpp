#include <windows.h>
#include "scene.h"
#include <sstream>
#include <tuple>
#include <filesystem>
namespace fs=std::filesystem;
struct GLB{
 vector<uint8_t> binary;
 vector<string> nodes,meshes,materials,views,accessors;
 struct Topology{int position=-1,normal=-1,uv=-1,indices=-1;unsigned start=0,size=0;};
 map<int,Topology> geometry;
 map<tuple<int,int,int>,int> meshIndex;
 map<pair<int,int>,int> colorIndex;
 map<pair<int,int>,int> materialIndex;
 string vec(V v){ostringstream a;a<<setprecision(9)<<"["<<v.x<<","<<v.y<<","<<v.z<<"]";return a.str();}
 int append(vector<string>&list,const string&data){int at=int(list.size());list.push_back(data);return at;}
 static string arrayText(const vector<string>&list){string t="[";for(auto&x:list){if(t.size()>1)t+=",";t+=x;}return t+"]";}
 void pad(){while(binary.size()%4)binary.push_back(0);}
 template<class T>int add(const vector<T>&arr,string type,int target=34962,string extra=""){
 pad();auto begin=reinterpret_cast<const uint8_t*>(arr.data());
 auto bytes=sizeof(T)*arr.size();auto offset=binary.size();
 binary.insert(binary.end(),begin,begin+bytes);
 int view=append(views,"{\"buffer\":0,\"byteOffset\":"+to_string(offset)+",\"byteLength\":"+to_string(bytes)+",\"target\":"+to_string(target)+"}");
 return append(accessors,"{\"bufferView\":"+to_string(view)+",\"componentType\":"+to_string(target==34963?5125:5126)+",\"count\":"+to_string(arr.size())+",\"type\":\""+type+"\""+extra+"}");
 }
 Topology base(const Batch&b,int id){
 if(geometry.count(id))return geometry[id];
 auto&shape=b.shapes[id];Topology info;
 auto start=b.indices.begin()+shape.first;
 vector<unsigned> idx(start,start+shape.count);
 unsigned a=*min_element(idx.begin(),idx.end()),z=*max_element(idx.begin(),idx.end());
 info.start=a;info.size=z-a+1;
 vector<V> p,n;vector<array<float,2>>uv;
 V lo=white*1e8f,hi=-lo;
 for(unsigned j=a;j<=z;j++){
 auto&vert=b.vertices[j];V v=vert.p;
 if(!isfinite(v.x+v.y+v.z))throw runtime_error("non-finite geometry");
 p.push_back(v);n.push_back(len(vert.n)>.001f?unit(vert.n):Y);uv.push_back({vert.u,vert.v});
 lo={min(lo.x,v.x),min(lo.y,v.y),min(lo.z,v.z)};
 hi={max(hi.x,v.x),max(hi.y,v.y),max(hi.z,v.z)};}
 for(auto&i:idx)i-=a;
 info.position=add(p,"VEC3",34962,",\"min\":"+vec(lo)+",\"max\":"+vec(hi));
 info.normal=add(n,"VEC3");info.uv=add(uv,"VEC2");info.indices=add(idx,"SCALAR",34963);
 return geometry[id]=info;}
 int color(const Batch&b,int shape,int m,Topology info,float side){
 if(m!=Body&&m!=Head&&m!=ArmSurface&&m!=LegSurface&&m!=Neck&&m!=Back&&m!=Can)return -1;
 auto key=make_pair(shape,m);
 if(colorIndex.count(key))return colorIndex[key];
 vector<V> a;V silver={.41f,.473f,.525f},red={.338f,.018f,.035f};
 for(unsigned j=0;j<info.size;j++){
 auto&pt=b.vertices[info.start+j];float q=abs(pt.u-.5f)*2*PI,u=abs(sinf(q)),h=pt.v;
 float r=0;
 if(m==Body){
 float band=.568f+.132f*powf(u,.72f)-.033f*s(.63f,.926f,u),inner=.611f+.758f*powf(u,1.072f);
 r=s(band-.009f,band+.009f,h)*(1-s(inner-.018f,inner+.01f,h));
 r=max(r,1-s(.099f+.16f*u,.105f+.16f*u,h));r=max(r,(1-s(.003f,.008f,u))*s(.68f,.72f,h));
 if(q>1.57f)r=max(r,1-s(.11f,.19f,u));}
 if(m==Head)r=s(2.29f,2.56f,q)*s(.47f,.68f,h);
 if(m==Neck)r=.134f+.866f*s(.412f,.881f,u);
 if(m==LegSurface)r=1-s(.207f,.221f,h+.075f*cosf(pt.u*4*PI));
 if(m==ArmSurface){
 float t=sinf(pt.u*2*PI)*side;
 r=s(.152f,.165f,h-.062f*t)*(1-s(.228f,.245f,h-.193f*t))*s(-.59f,-.35f,t);
 r=max(r,s(.101f,.167f,h)*s(.531f,.68f,t)*s(.692f,.561f,h));
 r=max(r,s(.487f,.508f,h-.042f*t)*s(-.087f,.136f,t)*(1-s(.563f,.592f,h-.32f*t)));}
 V rgb=mix(silver,red,r);
 if(m==Neck)rgb=rgb*.511f;
 if(m==Back){
 float x=pt.p.x*.456f,y=atan2f(pt.p.y-2.96f,pt.p.z+4.19f)*8.32f;
 float gx=floorf(x+.5f),gy=floorf(y+.5f);
 auto hash=[](float p,float q){
 auto frac=[](float z){return z-floorf(z);};
 float u=frac(p*.1031f),v=frac(q*.1031f);
 float t=u*(v+33.33f)+v*(u+33.33f)+u*(u+33.33f);
 return frac((u+v+2*t)*(u+t));};
 float a=hash(gx,gy),b=hash(gx+76,gy+17);
 float dx=(x-gx-.397f*(a-.5f))*(.922f+.359f*a);
 float dy=(y-gy-.397f*(b-.5f))*(1.13f-.404f*b);
 float k=s(2.431f,1.39f,abs(gx-.381f*sinf(gy)))*s(.022f,.091f,h)*s(1,.932f,h)*s(-.6f,2.7f,pt.p.y);
 rgb=mix(V{.108f,.087f,.071f},V{.912f,.028f,.069f},k*s(.352f,.121f,hypotf(dx,dy))*s(.123f,.382f,a+.042f));}
 if(m==Can){
 static const BeverageArt logo;
 int ix=min(logo.width-1,int(logo.width*pt.u)),iy=min(logo.height-1,int(logo.height*h));
 float x=2*pt.u+.44f;float d=x-floorf(x)-.5f-.63f*(h-.481f)+.104f*sinf(h*5.36f)+.311f;
 V print=mix(V{.382f,.009f,.018f},V{.917f,.248f,.117f},s(.086f,.012f,abs(d-.14f)));
 rgb=mix(print,white,logo.data[iy*logo.width+ix]/255.f);}
 a.push_back(rgb);}
 return colorIndex[key]=add(a,"VEC3");}
 int material(int m,V tint){
 V c=tint,emit{};float rough=.65f,metal=0;
 switch(m){
 case Body:case Head:case ArmSurface:case LegSurface:c=white;rough=.283f;metal=.72f;break;
 case Silver:case Metal:case Lip:c=mul(tint,{.423f,.47f,.519f});rough=.27f;metal=.77f;break;
 case Neck:c=white;metal=.64f;rough=.31f;break;
 case Back:c=white;rough=.509f;break;
 case Scarlet:c=mul(tint,{.357f,.017f,.038f});metal=.64f;rough=.31f;break;
 case Black:c={.014f,.017f,.021f};break;
 case Eye:emit={1,.71f,.233f};c=emit;break;
 case Pupil:emit={.89f,.46f,.092f};c=emit;break;
 case Ember:emit={.93f,.051f,.116f};c=emit;break;
 case Timer:emit={.038f,.933f,.749f};c=emit;break;
 case Alum:case Alloy:c=mul(tint,{.56f,.619f,.632f});metal=.83f;rough=.315f;break;
 case Can:c=white;rough=.271f;metal=.41f;break;
 case Teeth:c={.62f,.48f,.283f};rough=.38f;break;
 case Hide:c=mul(tint,{.159f,.137f,.108f});rough=.55f;break;
 case Claw:case Horn:c={.16f,.12f,.079f};rough=.41f;break;
 case Maw:c=mul(tint,{.219f,.017f,.034f});rough=.27f;break;
 case Crystal:case Curtain:case Glass:case Wall:c={.114f,.212f,.287f};rough=.23f;metal=.51f;break;
 case SignPaint:emit=tint*.37f;rough=.43f;break;
 case Dog:c={.138f,.124f,.091f};metal=.7f;rough=.37f;break;
 default:break;}
 c={sat(c.x),sat(c.y),sat(c.z)};emit={sat(emit.x),sat(emit.y),sat(emit.z)};
 int packed=int(c.x*255)|(int(c.y*255)<<8)|(int(c.z*255)<<16);
 auto key=make_pair(m,packed);if(materialIndex.count(key))return materialIndex[key];
 ostringstream out;out<<"{\"name\":\"material "<<m<<"\",\"doubleSided\":true,\"emissiveFactor\":"<<vec(emit)<<",\"pbrMetallicRoughness\":{\"baseColorFactor\":["<<c.x<<","<<c.y<<","<<c.z<<",1],\"metallicFactor\":"<<metal<<",\"roughnessFactor\":"<<rough<<"}}";
 return materialIndex[key]=append(materials,out.str());
 }
 void addScene(const Batch&b){
 for(size_t j=0;j<b.items.size();j++){
 if(int(j)==b.plume||b.items[j].empty())continue;
 auto t=base(b,int(j));
 for(auto&o:b.items[j]){
 int mat=int(o.o.w);
 int m=material(mat,o.tint.a);
 int c=color(b,int(j),mat,t,o.tint.w);
 auto key=make_tuple(int(j),m,c);
 if(!meshIndex.count(key)){
 ostringstream item;
 item<<"{\"name\":\""<<b.shapes[j].name<<"\",\"primitives\":[{\"attributes\":{\"POSITION\":"<<t.position<<",\"NORMAL\":"<<t.normal<<",\"TEXCOORD_0\":"<<t.uv;
 if(c>=0)item<<",\"COLOR_0\":"<<c;
 item<<"},\"indices\":"<<t.indices<<",\"material\":"<<m<<"}]}";
 meshIndex[key]=append(meshes,item.str());}
 ostringstream node;node<<setprecision(9)<<"{\"name\":\""<<b.shapes[j].name<<"\",\"mesh\":"<<meshIndex[key]<<",\"matrix\":[";
 // Orthogonalize small shear from nonuniform parent scale to retain glTF TRS compatibility.
 V x=o.x.a,y=o.y.a,z=o.z.a;
 V ax=unit(x),ay=unit(y-ax*dot(ax,y));
 y=ay*len(y);V az=cross(ax,ay);z=az*copysignf(len(z),dot(az,z));
 for(V a:{x,y,z})node<<a.x<<","<<a.y<<","<<a.z<<",0,";
 V p=o.o.a;node<<p.x<<","<<p.y<<","<<p.z<<",1]}";nodes.push_back(node.str());
 }}
 }
 void save(fs::path file){
 pad();ostringstream json;
 json<<"{\"asset\":{\"version\":\"2.0\",\"generator\":\"FrameLab 165 / parametric C++ geometry\"},\"scene\":0,\"scenes\":[{\"nodes\":[";
 for(size_t i=0;i<nodes.size();i++){if(i)json<<",";json<<i;}
 json<<"]}],\"nodes\":"<<arrayText(nodes)<<",\"meshes\":"<<arrayText(meshes)<<",\"materials\":"<<arrayText(materials)<<",\"accessors\":"<<arrayText(accessors)<<",\"bufferViews\":"<<arrayText(views)<<",\"buffers\":[{\"byteLength\":"<<binary.size()<<"}]}";
 string s=json.str();while(s.size()%4)s.push_back(' ');
 ofstream out(file,ios::binary);auto u=[&](unsigned i){out.write((char*)&i,4);};
 u(0x46546c67);u(2);u(unsigned(28+s.size()+binary.size()));u(unsigned(s.size()));u(0x4e4f534a);
 out.write(s.data(),s.size());u(unsigned(binary.size()));u(0x004e4942);
 out.write((char*)binary.data(),binary.size());out.close();
 if(!out)throw runtime_error("GLB output");
 cout<<file.string()<<" nodes "<<nodes.size()<<" mesh variants "<<meshes.size()<<" primitives "<<geometry.size()<<" bytes "<<(28+s.size()+binary.size())<<endl;
 }
};
int main()try{
 Scene s;fs::create_directories("delivery/models");
 auto save=[&](string name){GLB doc;doc.addScene(s.b);doc.save(fs::path("delivery/models")/(name+".glb"));s.b.reset();};
 s.evaluate(2175,1);s.b.items[s.b.box].pop_back();save("Hero");
 s.monster.draw(s.b,T{},.76f,-4,3262,.13f,0,.72f);save("Beast");
 s.prop.dog(T{},false);save("Statue");
 s.prop.soda(T{});save("Can");
 s.prop.rail({0,2.242f,0},X,0);save("Train");
 s.evaluate(2175);save("Shot-2175");
 s.evaluate(2950);save("Shot-2950");
 return 0;
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
