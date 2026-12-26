#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <thread>
#include "observe.h"
namespace gauge{
constexpr int columns=(W+15)/16,rows=(H+15)/16,units=columns*rows;
constexpr int auditFrames[]={148,242,338,391,512,608,734,830,867,1007,1056,1131,1188,1250,1356,1450,1475,1507,1610,1778,1844,1915,1950,1991,2025,2054,2086,2106,2129,2141,2160,2175,2183,2198,2289,2336,2407,2480,2586,2670,2722,2805,2830,2874,2906,2952,3000,3040,3063,3087,3121,3157,3262,3323,3409,3457,3499,3552,3630,3802};
struct Result{
 I n=0,exact=0,ok3=0,ok10=0,sum=0,ss=0,lum=0,edge=0,edges=0;
 double ssim=0;int frames=0;I patch=0;
 void include(const Result&b){
 n+=b.n;exact+=b.exact;ok3+=b.ok3;ok10+=b.ok10;sum+=b.sum;ss+=b.ss;lum+=b.lum;edge+=b.edge;edges+=b.edges;ssim+=b.ssim;patch+=b.patch;frames+=b.frames;}
 void save(ostream&out)const{
 if(!n||!patch)throw runtime_error("empty data set");
 out<<n<<","<<exact<<","<<ok3<<","<<ok10<<","<<sum/(3.*n)<<","<<double(lum)/n<<","<<double(ss)/(3*n)<<","<<10*log10(65025.*3*n/max<I>(1,ss))<<","<<ssim/patch<<","<<double(edge)/max<I>(1,edges);}
};
inline U heat(int value){
 constexpr V colors[]={{6,12,23},{19,81,101},{40,171,148},{239,206,94},{229,97,53},{133,24,65},{255,246,227}};
 constexpr float at[]={0,8,18,36,65,108,255};int id=0;while(id<5&&value>at[id+1])id++;
 V c=mix(colors[id],colors[id+1],ramp(at[id],at[id+1],float(value)));
 return U(c.x+.5f)|(U(c.y+.5f)<<8)|(U(c.z+.5f)<<16)|0xff000000u;}
struct Analyzer{
 Scene sc;Renderer gpu;Observer observe;
 int start,end,step,limit,mode;
 string tag;
 ifstream source{"work/source.yuv",ios::binary};
 ofstream csv,tiles,full,summary;
 vector<Byte> bytes=vector<Byte>(Raw),residue=vector<Byte>(N);
 vector<U> pixels,sourceRGB,simulated,err;
 Result all,story,holdout,shots[size(edits)-1];
 Analyzer(string title,int width,int low,int high,int jump,int throttle,int flags):gpu(width,width*9/16,sc.b,2048),observe(gpu),start(low),end(high),step(jump),limit(throttle),mode(flags),tag(title){
 if(end>F||start<0||end<=start||step<1||limit<0||width%32||width<320||width>7680)throw runtime_error("usage: gauge.exe name width first end step limit flags");
 ComPtr<IDXGIDevice> scheduler;if(SUCCEEDED(gpu.d.As(&scheduler)))scheduler->SetGPUThreadPriority(-4);
 csv.open("reports/"+tag+".csv");summary.open("reports/"+tag+"-groups.csv");
 tiles.open("work/"+tag+"-tiles.bin",ios::binary);
 if(flags&1)full.open("work/"+tag+"-max.bin",ios::binary);
 if(!csv||!summary||!tiles||((flags&1)&&!full)||!source)throw runtime_error("input/output");
 const char*head="pixels,exact_RGB,within3,within10,RGB_MAE,Y_MAE,RGB_MSE,PSNR_RGB,SSIM_Y_8x8,edge_Y_MAE";
 csv<<"frame,shot,story,"<<head<<",sigma,duty,triangles,instances,draws\n"<<setprecision(10);
 summary<<"category,frames,"<<head<<"\n"<<setprecision(10);}
 void compare(int f,bool keep){
 int shot=shotNumber(float(f));bool narrative=exposure::story(f);
 if(keep){sourceRGB.resize(N);simulated.resize(N);err.resize(N);}
 Result q;q.frames=1;
 int value[units]{},num[units]{};Byte grid[units]{};
 for(int y=0;y<H;y+=8)for(int x=0;x<W;x+=8){
 int sa=0,sb=0,saa=0,sab=0,sbb=0,area=0;
 int cell=y/16*columns+x/16;
 for(int v=y;v<min(H,y+8);v++)for(int u=x;u<min(W,x+8);u++){
 int k=v*W+u;U p=pixels[k];
 int a=p&255,b=bytes[k],uv=N+v/2*W+(u&~1);
 U g=referenceRGB(a,(p>>8)&255,(p>>16)&255);
 U r=referenceRGB(b,bytes[uv],bytes[uv+1]);
 if(keep){simulated[k]=g;sourceRGB[k]=r;}
 if(v<90&&(u<176||u>=950)){
 residue[k]=0;if(keep)err[k]=0xff241911;continue;}
 int dr=abs(int(g&255)-int(r&255)),dg=abs(int((g>>8)&255)-int((r>>8)&255)),db=abs(int((g>>16)&255)-int((r>>16)&255));
 int maxDiff=max(dr,max(dg,db)),sum=dr+dg+db;
 residue[k]=Byte(maxDiff);
 if(keep)err[k]=heat((sum+1)/3);
 q.exact+=maxDiff==0;q.ok3+=maxDiff<=3;q.ok10+=maxDiff<=10;q.n++;
 q.sum+=sum;q.ss+=dr*dr+dg*dg+db*db;q.lum+=abs(a-b);
 value[cell]+=sum;num[cell]+=3;
 if(v>0&&u>0&&v+1<H&&u+1<W){
 int slope=abs(int(bytes[k+1])-bytes[k-1])+abs(int(bytes[k+W])-bytes[k-W]);
 if(slope>41){q.edges++;q.edge+=abs(a-b);}}
 sa+=a;sb+=b;saa+=a*a;sab+=a*b;sbb+=b*b;area++;}
 if(area==64){
 double a=sa/64.,b=sb/64.;
 double va=saa/64.-a*a,vb=sbb/64.-b*b,ab=sab/64.-a*b;
 q.ssim+=((2*a*b+6.5025)*(2*ab+58.5225))/((a*a+b*b+6.5025)*(va+vb+58.5225));q.patch++;}}
 if(q.n!=656988||!isfinite(q.ssim))throw runtime_error("mask/SSIM");
 for(int i=0;i<units;i++)grid[i]=num[i]?Byte((value[i]+num[i]/2)/num[i]):0;
 tiles.write((const char*)grid,units);if(mode&1)full.write((char*)residue.data(),N);
 csv<<f<<","<<shot<<","<<narrative<<",";q.save(csv);
 auto&camera=exposure::model(float(f));
 csv<<","<<camera.spread<<","<<camera.duty<<","<<gpu.triangles<<","<<gpu.instances<<","<<gpu.calls<<"\n";
 all.include(q);shots[shot].include(q);
 if(narrative){story.include(q);if((f-edits[shot])%6!=0&&(f-edits[shot])%6!=3)holdout.include(q);}
 if(keep){
 auto save=[&](const string&name,vector<U>&v){bitmap("work/"+tag+"-"+name+"-"+to_string(f)+".bmp",v.data(),W,H);};
 save("predicted",simulated);save("source",sourceRGB);save("delta",err);}
 }
 void run(){
 auto t=Clock::now();
 for(int f=start;f<end;f+=step){
 bool keep=(mode&4)||((mode&2)&&find(begin(auditFrames),std::end(auditFrames),f)!=std::end(auditFrames));
 if(step>1||f==start)source.seekg(I(f)*Raw);
 if(!source.read((char*)bytes.data(),Raw))throw runtime_error("missing reference");
 observe.develop(sc,f,pixels,keep,"work/"+tag+"-master-");compare(f,keep);
 if((all.frames-1)%120==0||keep){
 csv.flush();cout<<f<<" "<<all.frames<<" elapsed "<<chrono::duration<double>(Clock::now()-t).count()<<"s"<<" keep="<<keep<<endl;}
 if(limit>0)this_thread::sleep_until(t+chrono::microseconds(I(all.frames)*1000000/limit));}
 auto report=[&](string name,Result&r){
 if(!r.n)return;
 summary<<name<<","<<r.frames<<",";r.save(summary);summary<<"\n";if(name.front()!='S'){cout<<name<<" "<<r.frames<<" ";r.save(cout);cout<<endl;}};
 report("all",all);report("story",story);report("unused_by_radiance",holdout);
 for(int i=0;i<int(size(shots));i++)report("S"+to_string(i),shots[i]);
 summary.flush();csv.flush();tiles.flush();if(mode&1)full.flush();
 if(!csv||!summary||!tiles||((mode&1)&&!full))throw runtime_error("disk write");}
};
}
int main(int argc,char**argv)try{
 auto get=[&](int k,int d){return argc>k?atoi(argv[k]):d;};
 gauge::Analyzer task(argc>1?argv[1]:"audit",get(2,2560),get(3,0),get(4,F),get(5,1),get(6,22),get(7,3));task.run();return 0;
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
