#define CALIBRATE_GAZE
#include "scene.h"
#include "least_squares.h"
#include <sstream>
using namespace Portrait;
struct Led{V ref{},pred{};bool present=false;};
int main(int argc,char**argv)try{
 ifstream in(argc>1?argv[1]:"reports/eye-renderA.csv");
 string row;getline(in,row);if(!in)throw runtime_error("eyecheck");
 Led lights[96][2]{};int count=0;
 while(getline(in,row)){
 replace(row.begin(),row.end(),',',' ');istringstream data(row);
 int f,j;float a,b,c;Led u;
 data>>f>>j>>u.ref.x>>u.ref.y>>a>>b>>c>>u.pred.x>>u.pred.y;
 if(!data||f<2114||f>=2210||j<0||j>1)throw runtime_error("row");
 u.present=true;lights[f-2114][j]=u;count++;}
 if(count<150)throw runtime_error("missing samples");
 Scene s;ofstream out("work/gaze_keys.h");
 out<<"#pragma once\nstatic constexpr Keyframe residual[]={\n"<<fixed<<setprecision(8);
 for(int i=0;i<96;i++){
 float f=2114.f+i;
 s.evaluate(f);auto&o=s.b.items[s.hero.helmet.skin].at(0);
 T head{unit(o.x.a),unit(o.y.a),unit(o.z.a),o.o.a};
 auto&c=s.cam;V shift{};float sum=0;
 for(int j=0;j<2;j++){
 auto&q=lights[i][j];if(!q.present)continue;
 // Local linear regression over observed trajectories. Every third frame
 // remains unused. This preserves a moving edge near the frame boundary.
 double xx=0,x=0,w=0;V y{},yx{};
 for(int u=max(0,i-5);u<min(96,i+6);u++){
 if((2114+u)%3==1||!lights[u][j].present)continue;
 int t=u-i;float r=bell(t/2.841f);
 xx+=t*t*r;x+=t*r;w+=r;y=y+lights[u][j].ref*r;yx=yx+lights[u][j].ref*(r*t);}
 if(w*xx-x*x<.01)continue;
 V expected=(y*float(xx)-yx*float(x))/float(w*xx-x*x);
 V delta=expected-q.pred;
 V anchor=head.o+head.z*1.58f+head.y*.4f+head.x*(j?.807f:-.807f);
 float z=c.project(anchor).z;
 float pixel=z*tanf(.5f*rad*c.fov)/270.f;
 shift=shift+head.unrot((c.right()*delta.x-c.up()*delta.y)*pixel);sum++;}
 shift=shift*(.968f/max(1.f,sum));
 if(len(shift)>.269f)shift=unit(shift)*.269f;
 out<<"{"<<f<<"f,";fit::write(out,shift);out<<",{}},\n";
 }
 out<<"};\n";if(!out)throw runtime_error("write");cout<<"Refined cervical translations from "<<count<<" lit measurements\n";
}catch(const exception&e){cerr<<e.what();return 1;}
