// Estimate the spread of a sampled edge after resizing and compression.
// The shape is measured on the original Y plane. No sharpening or colour
// conversion precedes the measurement. Each track stays inside one edit.
#include "timeline.h"
#include "format.h"
namespace infer{
struct Edge {
 float a,b,x,slope,sigma,rmse,speed=-1;
 int px,py,axis;
};
float cdf(float t){
 // A bounded normal CDF used only by the optical calibration tool.
 return .5f+.5f*erff(t*.707106781f);}
bool measure(const Byte*p,int h,int v,Edge&e){
 // Edge centre by contrast-weighted centroid, pooled over five parallel
 // scan lines. Estimate the tangent from the centroids, not pixel bins.
 float intercept=0,slope=0,low=0,high=0;
 float centers[5];
 for(int j=-2;j<=2;++j){
 auto q=p+j*v;
 float a=.5f*(q[-6*h]+q[-5*h]),b=.5f*(q[5*h]+q[6*h]),d=b-a;
 if(abs(d)<47||abs(q[-6*h]-q[-5*h])>11||abs(q[5*h]-q[6*h])>11)return false;
 if(j>-2&&abs(a-low/(j+2))+abs(b-high/(j+2))>23)return false;
 int drop=0;float m=0;
 for(int t=-5;t<=4;++t){
 float diff=float(q[(t+1)*h])-q[t*h];
 if(d*diff<0)drop+=int(abs(diff));m+=(t+.5f)*diff;}
 if(drop>7+abs(d)*.081f)return false;
 float x=m/d;centers[j+2]=x;intercept+=x/5;slope+=j*x/10;
 low+=a;high+=b;}
 low*=.2f;high*=.2f;
 if(abs(slope)>.94f||abs(intercept)>.981f)return false;
 for(int j=-2;j<=2;j++)if(abs(centers[j+2]-intercept-j*slope)>.482f)return false;
 float width=1,err=0;
 // Robust Gauss-Newton fit of the integrated normal distribution. Use
 // unsmoothed original samples to preserve their sub-pixel phases.
 for(int pass=0;pass<5;pass++){
 float a=.0001f,b=0,c=.0001f,d=0,u=0;
 err=0;
 for(int j=-2;j<=2;j++)for(int i=-5;i<=5;i++){
 float t=(i-intercept-j*slope)/width;
 float delta=(p[j*v+i*h]-low)/(high-low)-cdf(t);
 float dx=-.39894228f*expf(-.5f*t*t)/width;
 float w=dx/(1+delta*delta*100);
 a+=w*dx;b+=w*dx*t;c+=w*dx*t*t;d+=w*delta;u+=w*delta*t;
 err+=delta*delta;}
 if(pass<4){
 float det=1/max(.000001f,a*c-b*b);
 intercept+=clamp((c*d-b*u)*det,-.39f,.39f);
 width=clamp(width+clamp((a*u-b*d)*det,-.66f,.66f),.31f,3.2f);}}
 float rms=sqrtf(err/55);
 if(rms>.06f||abs(intercept)>.86f||width<=.311f||width>=3.18f)return false;
 e.a=low;e.b=high;e.x=intercept;e.slope=slope;e.rmse=rms;e.sigma=width/sqrtf(1+slope*slope);
 return true;}
float match(const Byte*p,const Byte*q,int along,int cross,float contrast){
 float cost[25];
 int best=-1;float err=1e12f;
 for(int x=-12;x<=12;x++){
 float value=0;
 for(int v=-2;v<=2;v+=2){
 for(int u=-5;u<=5;u++){
 int k=v*cross+u*along;float d=float(p[k])-q[k+x*along];value+=d*d;}}
 cost[x+12]=value;if(value<err){best=x+12;err=value;}}
 if(best==0||best==24||err>33*(25+contrast*contrast*.009f))return 1e4f;
 for(int j=0;j<25;++j)if(abs(j-best)>2&&cost[j]<err*1.45f+1000)return 1e4f;
 float a=cost[best-1],c=cost[best+1];
 return best-12+.5f*(a-c)/max(.001f,a+c-2*err);}
float percentile(vector<float> values,float t){
 if(values.empty())return -1;
 int index=min(int(values.size()-1),int(t*values.size()));
 nth_element(values.begin(),values.begin()+index,values.end());return values[index];}
struct Bin {
 vector<float> sigma,velocity;
 float speed=0;
 void add(const Edge&e){
 sigma.push_back(e.sigma);if(e.speed>=0){velocity.push_back(e.speed);speed+=e.speed;}}
};
struct Shot{
 Bin all,still,at[10];
 vector<float> tau;
 int histogram[8]{};
 long long misses=0,nFlat=0;
 double flat=0;
 void profile(const Edge&e){
 all.add(e);histogram[int(8*(e.x-floorf(e.x)))&7]++;
 if(e.speed>=0){
 at[min(9,int(e.speed))].add(e);
 if(e.speed<.45f)still.add(e);}
 else misses++;}
 void noise(const Byte*p,int f){
 // A flat-region diagnostic only, not a claimed codec quantization noise.
 for(int y=10+(f%17);y<H-8;y+=19)for(int x=10+(f%7);x<W-8;x+=23){
 if(y<96&&(x<182||x>=944))continue;
 int j=y*W+x,lo=255,hi=0;
 for(int k=0;k<8;k++)for(int u=0;u<8;u++){
 int v=p[j+k*W+u];lo=min(lo,v);hi=max(hi,v);}
 if(hi-lo>10||lo<19||hi>230)continue;
 for(int k=1;k<7;k++)for(int u=1;u<7;u++){
 int z=j+k*W+u;
 int r=4*p[z]-p[z-1]-p[z+1]-p[z-W]-p[z+W];flat+=r*r*.05;nFlat++;}}}
};
void run(){
 ifstream src("work/source.yuv",ios::binary);
 ofstream shot("reports/sensor.csv"),per("reports/edges.csv"),bin("reports/speeds.csv"),keys("work/sensor_keys.h"),examples("reports/edge-tracks.csv");
 if(!src||!shot||!per||!bin||!keys||!examples)throw runtime_error("sensor file open");
 shot<<"shot,first,last,edges,matched,still,phase_bins,sigma_p10,sigma_median,sigma_still_p15,sigma_used,speed_bins,shutter_raw,shutter_used,flat_rms\n";
 per<<"frame,edges,matches,p10_sigma,median_sigma,median_speed\n";
 bin<<"shot,speed_bin,n,avg_speed,p15_sigma,median_sigma\n";
 examples<<"frame,x,y,axis,offset,slope,width,normal_speed,rmse\n";
 keys<<"#pragma once\nstatic constexpr Sensor sensors[]={\n"<<fixed<<setprecision(6);
 vector<Byte> prev(Raw),next(Raw),frame(Raw);
 auto read=[&](int f,vector<Byte>&data){
 if(f>=F)return;if(!src.read((char*)data.data(),Raw))throw runtime_error("source truncated");};
 read(0,frame);read(1,next);
 for(int m=0;m+1<int(size(edits));m++){
 Shot fit;int a=edits[m],b=edits[m+1];bool story=(a>=90&&a!=1670&&a!=2210&&a!=3177&&a<3502);
 for(int f=a;f<b;f++){
 vector<float> widths,speeds;
 fit.noise(frame.data(),f);
 for(int axis=0;axis<2;axis++){
 int row=axis?1:W,col=axis?W:1,w=axis?H:W,h=axis?W:H;
 for(int y=22+(f*17)%7;y<h-22;y+=7){
 int last=-10;
 for(int x=22;x<w-22;x++){
 if(x<last+6)continue;
 int i=y*row+x*col;
 const Byte*p=frame.data()+i;
 if(abs(p[col]-p[-col])<26||abs(p[5*col]-p[-5*col])<48)continue;
 int px=axis?y:x,py=axis?x:y;
 if(py<112&&(px<198||px>=928))continue;
 int high=abs(p[col]-p[-col]);if(abs(p[0]-p[-2*col])>high||abs(p[0]-p[2*col])>=high)continue;
 Edge e;e.px=px;e.py=py;e.axis=axis;
 if(!measure(p,col,row,e))continue;
 last=x;
 if(f>a&&f+1<b){
 float u=match(p,prev.data()+i,col,row,abs(e.a-e.b)),v=match(p,next.data()+i,col,row,abs(e.a-e.b));
 if(abs(u+v)<.52f+.087f*abs(v-u)){
 e.speed=.5f*abs(u-v)/sqrtf(1+e.slope*e.slope);speeds.push_back(e.speed);}}
 if(e.speed>=0&&widths.size()<3)examples<<f<<","<<px<<","<<py<<","<<axis<<","<<e.x<<","<<e.slope<<","<<e.sigma<<","<<e.speed<<","<<e.rmse<<"\n";
 widths.push_back(e.sigma);fit.profile(e);
 }}}
 per<<f<<","<<widths.size()<<","<<speeds.size()<<","<<percentile(widths,.10f)<<","<<percentile(widths,.5f)<<","<<percentile(speeds,.5f)<<"\n";
 swap(prev,frame);swap(frame,next);read(f+2,next);}
 auto&v=fit.all.sigma;auto&frozen=fit.still.sigma;
 int phases=0;for(int count:fit.histogram)phases+=count>=15;
 float raw=percentile(frozen,.15f),low=percentile(v,.10f);
 float width=frozen.size()>=128&&phases>=6?raw:v.size()>=108?low:.72f;
 width=story?clamp(width,.41f,1.18f):.54f;
 for(int k=0;k<10;k++){
 auto&t=fit.at[k];
 int n=int(t.sigma.size());float velocity=t.speed/max(1,n),q=percentile(t.sigma,.15f);
 bin<<m<<","<<k<<","<<n<<","<<velocity<<","<<q<<","<<percentile(t.sigma,.5f)<<"\n";
 if(k>=2&&n>=32&&frozen.size()>=128&&phases>=6){
 fit.tau.push_back(sqrtf(max(0.f,12.f*(q*q-width*width)))/velocity);}}
 float est=percentile(fit.tau,.5f);
 float shutter=story?(fit.tau.size()>=3?.72f*clamp(est,.12f,.88f)+.28f*.5f:.5f):0;
 keys<<"{"<<a<<","<<width<<"f,"<<shutter<<"f},\n";
 shot<<m<<","<<a<<","<<b-1<<","<<v.size()<<","<<v.size()-fit.misses<<","<<frozen.size()<<","<<phases<<","<<low<<","<<percentile(v,.5f)<<","<<raw<<","<<width<<","<<fit.tau.size()<<","<<est<<","<<shutter<<","<<sqrt(fit.flat/max(1LL,fit.nFlat))<<endl;
 cout<<"frame "<<a<<" measured edges "<<v.size()<<" tracked "<<v.size()-fit.misses<<" sigma "<<width<<" shutter "<<shutter<<endl;}
 keys<<"};\n";keys.flush();if(!shot||!keys||!per||!bin||!examples)throw runtime_error("write");}
}
int main()try{infer::run();return 0;}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
