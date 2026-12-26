#include "format.h"
#include <vector>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <iostream>
#include <fstream>
using namespace std;
int main(){
 ifstream f("work/source.yuv",ios::binary);
 vector<Byte>a(Raw),b(Raw);int old[32]{};ofstream out("reports/cuts.csv");out<<"frame,absolute_difference,histogram_difference,mean\n";
 for(int k=0;k<F;k++){
 if(!f.read((char*)b.data(),Raw))return 1;
 int hist[32]{};float sum=0,ma=0,hd=0;int n=0;
 for(int y=0;y<H;y+=4)for(int x=0;x<W;x+=4){
 if(y<90&&(x>950||x<175))continue;
 int i=x+y*W;sum+=b[i];hist[b[i]>>3]++;ma+=abs(int(b[i])-int(a[i]));n++;}
 for(int i=0;i<32;i++){hd+=abs(hist[i]-old[i]);old[i]=hist[i];}ma/=n;hd/=n;sum/=n;
 if(ma>31||hd>.44)cout<<k<<" "<<int(ma)<<" "<<int(hd*100)<<" "<<int(sum)<<"\n";
 out<<k<<","<<ma<<","<<hd<<","<<sum<<"\n";swap(a,b);
 }}
