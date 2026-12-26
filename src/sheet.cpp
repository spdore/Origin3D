#include "image.h"
#include <string>
#include <iostream>
using namespace std;
int main(int argc,char**argv)try{
 if(argc<5)throw runtime_error("supply select columns width frame... or first step columns rows width");
 bool pick=string(argv[1])=="select";
 if(!pick&&argc<6)return 1;
 ifstream src("work/source.yuv",ios::binary);vector<Byte> buf(Raw);
 int start=pick?0:stoi(argv[1]),step=pick?1:stoi(argv[2]),nx=stoi(argv[pick?2:3]),sw=stoi(argv[pick?3:5]);
 if(nx<1||sw<16||sw>8192)return 1;
 int ny=pick?(argc-4+nx-1)/nx:stoi(argv[4]),sh=sw*9/16,w=nx*sw,h=ny*sh;
 if(ny<1||h>16000||w>16000)return 1;
 vector<U> img(size_t(w)*h);
 for(int j=0;j<(pick?argc-4:nx*ny);j++){int f=pick?stoi(argv[4+j]):start+j*step;if(f>=F)break;src.seekg(I(f)*Raw);if(!src.read((char*)buf.data(),Raw))return 1;
 for(int y=0;y<sh;y++)for(int x=0;x<sw;x++){int xx=x*W/sw,yy=y*H/sh;int uv=N+yy/2*W+(xx&~1);
 img[(j/nx*sh+y)*w+j%nx*sw+x]=referenceRGB(buf[yy*W+xx],buf[uv],buf[uv+1]);}}
 bitmap("work/"+(pick?string("ref"):to_string(start))+".bmp",img.data(),w,h);
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
