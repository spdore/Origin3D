#include "scene.h"
#include "hitbox.h"
#include "shutter.h"

namespace {
struct Contact{
 int count=0;V center{};
 void add(V p){count++;center=center+p;}
};
using KeyPair=pair<int,int>;
using Contacts=map<KeyPair,Contact>;
const char* label(Batch::Actor a){
 return a==Batch::Actor::hero?"hero":a==Batch::Actor::beast?"beast":a==Batch::Actor::building?"building":"street";}
void verify(const hitbox::Frame&f,const Contacts&hits,hitbox::Check check){
 // Audit coverage, including rings at split boundaries and repeated shapes.
 map<KeyPair,unsigned> cursor;
 for(auto&part:f.parts){
  auto&src=part.source;
  auto&next=cursor[{src.shape,src.instance}];
  if(part.first!=f.b.shapes[src.shape].first+next||part.count%3)throw runtime_error("invalid index range");
  next+=part.count;
  for(unsigned i=0;i<part.count;i++)if(!part.box.contains(f.point(part,i)))
   throw runtime_error(string("vertex outside box: ")+src.group);
 }
 for(auto&ref:f.b.solids)if(cursor[{ref.shape,ref.instance}]!=f.b.shapes[ref.shape].count)
  throw runtime_error("incomplete mesh");
 // Disable all box pruning. A loose proxy may add candidates, never drop hits.
 map<KeyPair,int> counts;
 f.collide([&](int a,int b,V){counts[{a,b}]++;},check,false);
 if(counts.size()!=hits.size())throw runtime_error("box pruning changed contact groups");
 for(auto&[k,n]:counts){
  if(!f.parts[k.first].box.overlaps(f.parts[k.second].box))throw runtime_error("separated boxes contain a crossing");
  if(hits.at(k).count!=n)throw runtime_error("box pruning changed pair count");
 }
}
struct Sample{
 float frame,time;
 int index;
 void write(ostream&out)const{
  out<<frame;
  if(index>=0)out<<','<<index<<','<<time;
 }
};
void dumpBoxes(ostream&out,Sample sample,const hitbox::Frame&f,const Contacts&hits){
 vector<int> total(f.parts.size());
 for(auto&[key,c]:hits){
  total[key.first]+=c.count;
  if(key.second!=key.first)total[key.second]+=c.count;}
 auto emit=[&](V p){out<<','<<p.x<<','<<p.y<<','<<p.z;};
 for(size_t i=0;i<f.parts.size();i++){
  auto&part=f.parts[i];auto&src=part.source;
  sample.write(out);out<<','<<i<<','<<label(src.actor)<<','<<src.group<<','<<src.shape<<','<<src.instance
     <<','<<part.first<<','<<part.count/3<<','<<total[i];
  auto&axes=part.box.frame;
  emit(axes.o);emit(axes.x);emit(axes.y);emit(axes.z);emit(part.box.half);
  out<<'\n';
 }
}
}
int main(int argc,char**argv)try{
 if(argc<5){cerr<<"hitboxes output-prefix first end-exclusive step [--self | --buildings | --street] [--boxes] [--verify] [--strict] [--shutter]\n";return 1;}
 string prefix=argv[1];
 auto number=[](const string&s){
  size_t n;double x=stod(s,&n);
  if(n!=s.size()||!isfinite(x))throw runtime_error("invalid frame or step");
  return x;};
 double first=number(argv[2]),end=number(argv[3]),step=number(argv[4]);
 if(first<0||float(end)<=float(first)||end>edits[size(edits)-1]||step<=0||float(end-step)>=float(end))
  throw runtime_error("invalid frame range");
 bool writeBoxes=false,audit=false,strict=false,buildings=false,street=false,self=false,shutter=false;
 for(int i=5;i<argc;i++){
  string arg=argv[i];
  if(arg=="--boxes")writeBoxes=true;
  else if(arg=="--verify")audit=true;
  else if(arg=="--strict")strict=true;
  else if(arg=="--buildings")buildings=true;
  else if(arg=="--street")street=true;
  else if(arg=="--self")self=true;
  else if(arg=="--shutter")shutter=true;
  else throw runtime_error("unknown option: "+arg);
 }
 if(int(street)+int(self)+int(buildings)>1)throw runtime_error("choose one of --self, --street or --buildings");
 ofstream csv(prefix+".csv"),boxes;
 if(!csv)throw runtime_error("cannot open contact output");
 using hitbox::Check;
 auto check=self?Check::body:street?Check::street:buildings?Check::buildings:Check::actors;
 const char* timeFields=shutter?"frame,index,time,":"frame,";
 csv<<setprecision(9)<<timeFields;
 if(self)csv<<"box_a,box_b,part_a,part_b,";
 else if(street)csv<<"actor,actor_box,street_box,actor_part,street_part,";
 else if(buildings)csv<<"actor,actor_box,building_box,actor_part,building_part,";
 else csv<<"hero_box,beast_box,hero_part,beast_part,";
 csv<<"pairs,x,y,z\n";
 if(writeBoxes){
  boxes.open(prefix+"-boxes.csv");if(!boxes)throw runtime_error("cannot open box output");
  boxes<<setprecision(9)<<timeFields
       <<"id,actor,part,shape,instance,first,triangles,pairs,cx,cy,cz,xx,xy,xz,yx,yy,yz,zx,zy,zz,hx,hy,hz\n";}
 Scene s;s.b.captureSolids=true;s.b.captureBuildings=buildings;s.b.captureStreet=street;
 long long grand=0,samples=0,covered=0,affected=0;
 auto evaluate=[&](Sample sample){
  s.evaluate(sample.time);
  hitbox::Frame f(s.b,s.hero);
  bool ready=self?!f.body().empty():!f.hero.empty()&&!f.beast.empty()&&(!buildings||!f.buildings.empty())&&(!street||!f.street.empty());
  if(!ready&&(audit||strict))throw runtime_error("missing collision geometry at "+to_string(sample.time));
  if(ready)covered++;
  Contacts hits;
  f.collide([&](int a,int b,V p){hits[{a,b}].add(p);},check);
  if(audit)verify(f,hits,check);
  if(writeBoxes)dumpBoxes(boxes,sample,f,hits);
  samples++;
  if(hits.empty()){
   sample.write(csv);
   csv<<(buildings||street?",":"")<<",-1,-1,,,0,0,0,0\n";
   return;
  }
  affected++;
  for(auto&[k,c]:hits){
   auto&h=f.parts[k.first];auto&m=f.parts[k.second];
   V p=c.center/float(c.count);
   sample.write(csv);csv<<',';
   if(buildings||street)csv<<label(h.source.actor)<<',';
   csv<<k.first<<','<<k.second<<','<<h.source.group<<','<<m.source.group<<','<<c.count<<','<<p.x<<','<<p.y<<','<<p.z<<'\n';
   grand+=c.count;
  }
 };
 for(long long i=0;;i++){
  float t=float(first+i*step);if(t>=float(end))break;
  if(shutter){
   for(int j=0;j<int(size(exposure::jitter));j++)evaluate({t,exposure::timeAt(t,j),j});
  }else evaluate({t,t,-1});
  if(i%32==0){csv.flush();if(writeBoxes)boxes.flush();}
 }
 csv.close();if(writeBoxes)boxes.close();
 if(!csv||(writeBoxes&&!boxes))throw runtime_error("cannot write report");
 cout<<samples<<" samples, "<<covered<<(self?" with body, ":street?" with both actors and street, ":buildings?" with both actors and buildings, ":" with both actors, ")
     <<affected<<" with crossings, "<<grand<<" intersecting pairs"
     <<(audit?" (coverage and unfiltered counts verified)":"")<<'\n';
 // Always finish the report, including later frames, before failing a check.
 return strict&&affected?2:0;
}catch(const exception&e){cerr<<e.what()<<'\n';return 1;}
