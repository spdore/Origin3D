#pragma once
#include "gpu.h"
#include "scene.h"
struct Stopwatch{
 Renderer&g;
 using Q=ComPtr<ID3D11Query>;
 Q make(D3D11_QUERY kind){
 D3D11_QUERY_DESC q{kind,0};Q p;check(g.d->CreateQuery(&q,&p),"query");return p;}
 template<class T>T value(Q& q){
 T v{};HRESULT hr;
 while((hr=g.ctx->GetData(q.Get(),&v,sizeof(T),0))==S_FALSE)SwitchToThread();
 check(hr,"timestamp");return v;
 }
 void bench(Scene&sc,int count,int first,int last,int stride,string path){
 ofstream csv(path);csv<<"index,source_frame,cpu_ms,timeline_ms,triangles,draws,instances\n";
 for(int j=0;j<90;j++){float f=first+(last-first)*float(j)/90;sc.evaluate(f);g.render(sc.b,sc.cam,sc.light,f);}
 auto disjoint=make(D3D11_QUERY_TIMESTAMP_DISJOINT);auto fence=make(D3D11_QUERY_EVENT);
 vector<float> times,cpus;vector<Q> stamps;vector<int> tri,calls,inst;
 vector<float> frames;
 for(int k=0;k<=count;k++)stamps.push_back(make(D3D11_QUERY_TIMESTAMP));
 g.ctx->End(fence.Get());value<BOOL>(fence);
 g.ctx->Begin(disjoint.Get());g.ctx->End(stamps[0].Get());auto now=Clock::now();
 for(int j=0;j<count;j++){
 float f=first+(last-first)*(stride?float((I(j)*stride)%count):float(j))/count;frames.push_back(f);
 auto t=Clock::now();sc.evaluate(f);g.render(sc.b,sc.cam,sc.light,f);
 g.ctx->End(stamps[j+1].Get());
 cpus.push_back(chrono::duration<float,milli>(Clock::now()-t).count());
 tri.push_back(g.triangles);calls.push_back(g.calls);inst.push_back(g.instances);
 }
 g.ctx->End(disjoint.Get());g.ctx->End(fence.Get());g.ctx->Flush();value<BOOL>(fence);
 double wall=chrono::duration<double>(Clock::now()-now).count();
 auto r=value<D3D11_QUERY_DATA_TIMESTAMP_DISJOINT>(disjoint);if(r.Disjoint||!r.Frequency)throw runtime_error("disjoint timestamp");
 auto prev=value<UINT64>(stamps[0]);int misses=0;
 for(int k=0;k<count;k++){
 auto end=value<UINT64>(stamps[k+1]);float ms=float(double(end-prev)*1000./r.Frequency);
 prev=end;times.push_back(ms);if(ms>1000./165)misses++;
 csv<<k<<","<<frames[k]<<","<<cpus[k]<<","<<ms<<","<<tri[k]<<","<<calls[k]<<","<<inst[k]<<"\n";}
 sort(times.begin(),times.end());sort(cpus.begin(),cpus.end());
 cout<<"offscreen, no vsync, first "<<first<<" last(exclusive) "<<last<<" count "<<count<<" wall_s "<<wall<<" frames_per_s "<<count/wall<<endl;
 cout<<"timeline interval mean "<<accumulate(times.begin(),times.end(),0.)/count<<" p50 "<<times[count/2]<<" p95 "<<times[count*95/100]<<" p99 "<<times[count*99/100]<<" max "<<times.back()<<" ms, over 6.0606ms "<<misses<<endl;
 cout<<"CPU submit median "<<cpus[count/2]<<" p95 "<<cpus[count*95/100]<<" ms, max triangles submitted "<<*max_element(tri.begin(),tri.end())<<endl;
 }
};
struct Inspect{
 Renderer&g;Image depthRead;
 void scan(Scene&sc,int low,int high,int step,string name){
 for(auto&v:sc.b.vertices){
 float q=dot(v.n,v.n);
 if(!isfinite(q)||q<.97f||q>1.03f||!isfinite(v.p.x+v.p.y+v.p.z))throw runtime_error("static vertex "+to_string(&v-sc.b.vertices.data())+" norm squared "+to_string(q));}
 depthRead=g.texture(g.width,g.height,DXGI_FORMAT_R32_TYPELESS,0);
 vector<U>rgb;vector<float>z;
 vector<Byte> lastRender(size_t(g.width)*g.height),lastReference(lastRender.size());
 ofstream csv(name);csv<<"frame,triangles,instances,draws,avg_Y,ref_Y,meanRGB_error,depth01,depth50,depth95,below_1m,eye_error_px,gem_error_px,PSNR_RGB,SSIM_Y_8x8,exact_RGB,pixels,RGB_MSE,render_motion,source_motion,vertical_fov,camera_roll\n";
 ifstream src("work/source.yuv",ios::binary);vector<Byte> ref(Raw);
 double totalSSIM=0,totalSSE=0;I totalPixels=0,totalMatched=0;int totalRef=0;
 int covered=0,close=0;double errSum=0,eyeSum=0,gemSum=0;int eyeCount=0,gemCount=0;
 for(int i=low;i<high;i+=step){
 sc.evaluate(float(i));g.render(sc.b,sc.cam,sc.light,float(i));g.pixels(rgb);
 bool reference=false;
 if(src){src.seekg(I(i)*Raw);reference=bool(src.read((char*)ref.data(),Raw));}
 double mean=0,err=0,number=0,change=0,referenceMotion=0;
 if(sc.light.fade>0)covered++;
 z.clear();
 if(sc.light.fade>0){
 g.ctx->CopyResource(depthRead.tex.Get(),g.depth.tex.Get());
 D3D11_MAPPED_SUBRESOURCE map{};
 check(g.ctx->Map(depthRead.tex.Get(),0,D3D11_MAP_READ,0,&map),"depth");
 for(int y=0;y<g.height;y+=2)for(int x=0;x<g.width;x+=2){
 float d=((float*)((char*)map.pData+map.RowPitch*y))[x];
 if(!isfinite(d))throw runtime_error("nonfinite depth");
 z.push_back(.06f/(1.00006f-d));}
 g.ctx->Unmap(depthRead.tex.Get(),0);
 }else z.push_back(1000);
 const int spacing=g.width==W&&g.height==H?1:2;
 double sumSquared=0;I matched=0;double ssim=0;int patches=0;
 // SSIM on non-overlapping 8x8 luma windows, no patches touched by either overlay.
 for(int top=0;top<g.height;top+=8*spacing)for(int left=0;left<g.width;left+=8*spacing){
 int sr=0,st=0,srr=0,stt=0,srt=0,valid=0;
 for(int y=top;y<min(g.height,top+8*spacing);y+=spacing)for(int x=left;x<min(g.width,left+8*spacing);x+=spacing){
 int xx=spacing==1?x:x*W/g.width,yy=spacing==1?y:y*H/g.height;
 if(yy<90&&(xx<176||xx>=950))continue;
 auto c=rgb[g.width*y+x];int r=c&255,g1=c>>8&255,b=c>>16&255;
 int Y1=(66*r+129*g1+25*b+128)/256+16;
 mean+=Y1;
 int pos=y*g.width+x;
 if(i>low)change+=abs(Y1-lastRender[pos]);
 lastRender[pos]=Byte(Y1);
 if(reference){
 int uv=N+yy/2*W+(xx&~1);int Y2=ref[yy*W+xx];
 if(i>low)referenceMotion+=abs(Y2-lastReference[pos]);lastReference[pos]=Byte(Y2);
 U v=referenceRGB(Y2,ref[uv],ref[uv+1]);
 int dr=r-int(v&255),dg=g1-int((v>>8)&255),db=b-int((v>>16)&255);
 int delta=abs(dr)+abs(dg)+abs(db);
 matched+=delta==0;
 err+=delta;
 sumSquared+=dr*dr+dg*dg+db*db;
 sr+=Y1;st+=Y2;srr+=Y1*Y1;stt+=Y2*Y2;srt+=Y1*Y2;valid++;}
 number++;}
 if(valid==64){
 double a=sr/64.,b=st/64.;
 double va=srr/64.-a*a,vb=stt/64.-b*b,vab=srt/64.-a*b;
 ssim+=((2*a*b+6.5025)*(2*vab+58.5225))/((a*a+b*b+6.5025)*(va+vb+58.5225));patches++;}
 }
 double mse=sumSquared/(3.*number);
 double psnr=mse==0?999.:10*log10(65025./mse);
 ssim/=max(1,patches);
 if(reference){totalSSIM+=ssim;totalSSE+=sumSquared;totalMatched+=matched;totalPixels+=I(number);totalRef++;}
 if(!isfinite(mean)||!isfinite(sc.cam.fov)||sc.cam.fov<1||sc.cam.fov>145)throw runtime_error("invalid camera");
 for(int j=sc.b.liveStart;j<sc.b.liveEnd;j++){
 auto&v=sc.b.vertices[j];float q=dot(v.n,v.n);
 if(!isfinite(q)||q<.97f||q>1.03f||!isfinite(v.p.x+v.p.y+v.p.z))throw runtime_error("deformed vertex "+to_string(j)+" at frame "+to_string(i));}
 for(auto&shape:sc.b.items)for(auto&o:shape)if(!isfinite(o.o.a.x+o.o.a.y+o.o.a.z+o.x.w+o.y.w+o.z.w))throw runtime_error("invalid transform");
 mean/=number;err/=3*number;errSum+=err;
 sort(z.begin(),z.end());float nearPixels=float(lower_bound(z.begin(),z.end(),1.f)-z.begin())/z.size();
 if(nearPixels>.45f)close++;
 auto pixelError=[&](V p,V a){V d=sc.cam.project(p)-a;return len({d.x*W,d.y*H,0});};
 Marks mark{float(i)};float re=-1,rc=-1;
 if(i>=2121&&i<2210&&mark.eye.x>0){re=pixelError(sc.hero.eyePoint,mark.eye);eyeSum+=re*re;eyeCount++;}
 if(i>=2090&&i<2210&&mark.gem.x>0){rc=pixelError(sc.hero.gemPoint,mark.gem);gemSum+=rc*rc;gemCount++;}
 csv<<i<<","<<g.triangles<<","<<g.instances<<","<<g.calls<<","<<mean<<","<<observations[i].luma/10<<","<<(reference?err:-1)<<","<<z[z.size()/100]<<","<<z[z.size()/2]<<","<<z[z.size()*95/100]<<","<<nearPixels<<","<<re<<","<<rc<<","<<(reference?psnr:-1)<<","<<(reference?ssim:-1)<<","<<matched<<","<<I(number)<<","<<mse<<","<<change/number<<","<<referenceMotion/number<<","<<sc.cam.fov<<","<<sc.cam.roll<<"\n";
 }
 cout<<"Scanned "<<(high-low+step-1)/step<<" visible "<<covered<<" depth < 1m on over 45% of sampled pixels at "<<close<<" frames."<<endl;
 if(totalRef)cout<<"Raster "<<g.width<<"x"<<g.height<<" samples "<<totalPixels<<" matched "<<totalMatched<<" overall PSNR RGB "<<10*log10(3.*totalPixels*65025./max(1.,totalSSE))<<" dB, mean 8x8 luma SSIM "<<totalSSIM/totalRef<<endl;
 cout<<"RGB MAE "<<errSum/((high-low+step-1)/step)<<" eye target RMS "<<sqrt(eyeSum/max(1,eyeCount))<<" ("<<eyeCount<<") gem target RMS "<<sqrt(gemSum/max(1,gemCount))<<" ("<<gemCount<<") px"<<endl;
 }
};
