#pragma once
#include "gpu.h"
#include "scene.h"
namespace calibration{
struct Hist{
 array<array<unsigned,256>,4> count{};unsigned samples=0;
 void push(U rgb){
 unsigned r=rgb&255,g=(rgb>>8)&255,b=(rgb>>16)&255;
 count[0][r]++;count[1][g]++;count[2][b]++;count[3][(77*r+150*g+29*b)>>8]++;samples++;}
 float quantile(int c,float fraction)const{
 unsigned thresh=unsigned(fraction*samples),sum=0;
 for(int i=0;i<256;i++){sum+=count[c][i];if(sum>thresh)return i/255.f;}
 return 1;}
};
constexpr float grid[]={0,.10f,.22f,.36f,.56f,.8f,1.f};
array<float,7> curve(const Hist&base,const Hist&ref,int channel){
 // Fit a piecewise linear variable to corresponding quantiles.
 double lhs[7][8]={};array<float,7> out{};
 for(int i=0;i<7;i++){
 double penalty=i==0||i==6?24:3.3;
 lhs[i][i]=penalty;lhs[i][7]=penalty*grid[i];}
 for(int i=0;i<97;i++){
 float u=(i+.5f)/97,x=base.quantile(channel,u),y=ref.quantile(channel,u);
 int j=0;while(j<5&&x>grid[j+1])j++;
 float v=ramp(grid[j],grid[j+1],x);double w[]={1-v,v};
 for(int m=0;m<2;m++){
 for(int n=0;n<2;n++)lhs[j+m][j+n]+=w[m]*w[n];
 lhs[j+m][7]+=w[m]*y;}}
 for(int i=0;i<7;i++){
 double pivot=lhs[i][i];for(int j=0;j<=7;j++)lhs[i][j]/=pivot;
 for(int j=0;j<7;j++)if(j!=i){double a=lhs[j][i];for(int k=0;k<8;k++)lhs[j][k]-=a*lhs[i][k];}}
 for(int i=0;i<7;i++)out[i]=clamp(float(lhs[i][7]),grid[i]-.234f,grid[i]+.234f);
 for(int i=1;i<7;i++)out[i]=max(out[i],out[i-1]+.41f*(grid[i]-grid[i-1]));
 for(int i=5;i>=0;i--)out[i]=min(out[i],out[i+1]-.41f*(grid[i+1]-grid[i]));
 return out;}
void fit(Scene&sc,Renderer&gpu,int step){
 constexpr int cuts[]={90,325,359,462,584,697,804,858,941,1035,1092,1161,1670,1745,1950,2210,2282,2563,2776,2879,3086,3177,3249,3351,3502};
 ifstream file("work/source.yuv",ios::binary);if(!file)throw runtime_error("source.yuv needed only for calibration");
 vector<Byte> raw(Raw);vector<U>rgb;
 ofstream report("reports/palette.csv");report<<"start,end,source_median,base_median,source_90,base_90\n";
 ofstream header("work/palette.h");header<<"#pragma once\nstatic constexpr ColorKey keys[]={\n"<<fixed<<setprecision(6);
 for(int k=1;k<int(size(cuts));k++){
 int begin=cuts[k-1],end=cuts[k];if(begin==1670||begin==2210||begin==3177)continue;
 int n=max(1,int(roundf((end-begin)/((begin>=1161&&begin!=1745)?31.f:58.f))));
 for(int span=0;span<n;span++){
 int a=begin+(end-begin)*span/n,z=begin+(end-begin)*(span+1)/n;
 Hist source,base;
 for(int f=a;f<z;f+=step){
 file.seekg(I(f)*Raw);if(!file.read((char*)raw.data(),Raw))throw runtime_error("read reference");
 sc.evaluate(float(f));gpu.render(sc.b,sc.cam,sc.light,float(f));gpu.pixels(rgb);
 for(int y=0;y<gpu.height;y+=2)for(int x=0;x<gpu.width;x+=2){
 int u=x*W/gpu.width,v=y*H/gpu.height;
 if(v<90&&(u<176||u>=950))continue;
 int uv=N+v/2*W+(u&~1);
 source.push(referenceRGB(raw[v*W+u],raw[uv],raw[uv+1]));base.push(rgb[y*gpu.width+x]);}
 }
 auto l=curve(base,source,3);auto r=curve(base,source,0),g=curve(base,source,1),b=curve(base,source,2);
 report<<a<<","<<z<<","<<source.quantile(3,.5)<<","<<base.quantile(3,.5)<<","<<source.quantile(3,.9)<<","<<base.quantile(3,.9)<<"\n";
 header<<"{"<<a<<","<<z<<",{";
 for(int i=0;i<7;i++){
 float v=(a>=697&&a<941)?.926f:(a>=3249||a>=1745&&a<1950)?.863f:.791f;
 V p=mix(white*grid[i],mix(white*l[i],V{r[i],g[i],b[i]},.68f),v);
 header<<"{"<<sat(p.x)<<"f,"<<sat(p.y)<<"f,"<<sat(p.z)<<"f},";}
 header<<"}},\n";
 }}header<<"};\n";cout<<"calibrated work/palette.h\n";
}
}
