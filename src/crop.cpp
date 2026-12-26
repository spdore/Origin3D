#include "image.h"
#include <string>
#include <iostream>
using namespace std;
// Contact sheets of local reference observations, coordinates in a 960x540 plane.
int main(int argc,char**argv)try{
 if(argc<8||(argc-5)%3!=0)throw runtime_error("columns box_w box_h scale [frame left top]...");
 int nx=atoi(argv[1]),rw=atoi(argv[2]),rh=atoi(argv[3]),k=atoi(argv[4]),count=(argc-5)/3;
 if(nx<1||nx>16||rw<1||rw>960||rh<1||rh>540||k<1||k>5)return 2;
 int ny=(count+nx-1)/nx,w=nx*rw*k,h=ny*rh*k;
 if(w>12000||h>12000)return 2;
 ifstream src("work/source.yuv",ios::binary);vector<Byte> buf(Raw);
 vector<U> img(size_t(w)*h);
 for(int j=0;j<count;j++){
 int f=atoi(argv[5+j*3]),u=atoi(argv[6+j*3]),v=atoi(argv[7+j*3]);
 if(f<0||f>=F)throw runtime_error("frame");
 src.seekg(I(f)*Raw);if(!src.read((char*)buf.data(),Raw))return 1;
 for(int y=0;y<rh*k;y++)for(int x=0;x<rw*k;x++){
 int xx=clamp((u*k+x)*W/(960*k),0,W-1),yy=clamp((v*k+y)*H/(540*k),0,H-1);int uv=N+yy/2*W+(xx&~1);
 img[(j/nx*rh*k+y)*w+j%nx*rw*k+x]=referenceRGB(buf[yy*W+xx],buf[uv],buf[uv+1]);}}
 bitmap("work/crop.bmp",img.data(),w,h);
}catch(const exception&e){cerr<<e.what()<<endl;return 1;}
