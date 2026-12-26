#include "trace.h"
int main(int argc,char**argv){
 if(argc<4)return 1;
 Scene s;float f=stof(argv[1]);s.evaluate(f);
 int w=atoi(argv[2]),h=w*9/16;auto&b=s.b;
 for(int j=3;j<argc-1;j+=2){
 int x=atoi(argv[j]),y=atoi(argv[j+1]);
 auto hit=trace(b,s.cam,(x+.5f)/w,(y+.5f)/h);
 cout<<x<<" "<<y;
 if(hit.shape<0){cout<<" sky\n";continue;}
 cout<<" "<<b.shapes[hit.shape].name<<" ["<<hit.shape<<" mat "<<hit.material<<"] "<<hit.u<<","<<hit.v<<" z"<<hit.z;
 auto print=[](V p){cout<<" ("<<p.x<<","<<p.y<<","<<p.z<<")";};
 print(hit.point);print(hit.normal);
 V v=unit(hit.point-s.cam.eye);
 print(v-hit.normal*(2*dot(hit.normal,v)));
 cout<<endl;}
 auto test=[&](int id){
 const auto&mesh=b.shapes[id];auto&obj=b.items[id].front();
 T t{obj.x.a,obj.y.a,obj.z.a,obj.o.a};
 double high=0;int pos=0;
 for(int j=0;j<(int)mesh.count;j+=3){
 for(int k=0;k<3;k++){
 auto a=b.indices[mesh.first+j+k],c=b.indices[mesh.first+j+(k+1)%3];
 float l=len(t.rot(b.vertices[a].p-b.vertices[c].p));if(l>high){high=l;pos=a;}}}
 auto&v=b.vertices[pos];auto px=s.cam.project(t(v.p));
 cout<<mesh.name<<" longest "<<high<<" at "<<v.u<<","<<v.v<<" screen "<<px.x*w<<","<<px.y*h<<endl;};
 if(!b.items[s.hero.chest].empty()){
 test(s.hero.glove[0].palm.shape);
 for(auto k:s.hero.glove[0].tube)test(k.shape);
 test(s.hero.armLive[0].shape);test(s.hero.chest);}
}
