#pragma once
#include "geometry.h"
// Damped Gauss-Newton solve with sparse finite-difference columns. The
// physical model supplies residuals in observation-standard-deviation units.
namespace fit {
using Vec=vector<double>;
struct Errors{
 Vec terms;double score=0;
 void operator()(double r){
 if(!isfinite(r))throw runtime_error("non-finite equation");
 terms.push_back(r);score+=r*r;}
 void robust(double r,double limit){
 (*this)(r*sqrt(2./(1+sqrt(1+r*r/(limit*limit)))));}
};
template<class Objective>Vec solve(Vec x,const Objective&cost,int iterations=60,double eps=.001,double lambda=2,bool verbose=true){
 int n=(int)x.size();double last=1e18;
 using Row=vector<pair<int,double>>;
 for(int k=0;k<iterations;k++){
 auto cur=cost(x);int m=(int)cur.terms.size();
 vector<Row> jac(m);Vec normal(n*n),rhs(n);
 for(int j=0;j<n;j++){
 auto test=x;test[j]+=eps;auto u=cost(test);
 if(u.terms.size()!=cur.terms.size())throw runtime_error("varying residual count");
 for(int i=0;i<m;i++){
 double d=(u.terms[i]-cur.terms[i])/eps;
 if(d!=0)jac[i].push_back({j,d});}}
 for(int i=0;i<m;i++)for(auto[j,d]:jac[i]){
 rhs[j]-=d*cur.terms[i];auto a=normal.data()+n*j;
 for(auto[l,e]:jac[i])a[l]+=d*e;}
 for(int j=0;j<n;j++)normal[j*n+j]+=lambda*(1+.003*normal[j*n+j]);
 for(int a=0;a<n;a++){
 for(int i=a+1;i<n;i++){
 if(normal[i*n+a]==0)continue;
 double ratio=normal[i*n+a]/normal[a*n+a];
 rhs[i]-=rhs[a]*ratio;
 for(int j=a+1;j<n;j++)normal[i*n+j]-=ratio*normal[a*n+j];}}
 for(int i=n-1;i>=0;i--){
 for(int j=i+1;j<n;j++)rhs[i]-=rhs[j]*normal[i*n+j];
 rhs[i]/=normal[i*n+i];}
 Vec trial=x;
 for(int i=0;i<n;i++)trial[i]+=rhs[i];
 double score=cost(trial).score;
 if(verbose&&(k%10==0||k+1==iterations))cout<<k<<" score "<<cur.score<<" trial "<<score<<" damping "<<lambda<<" dims "<<m<<" x "<<n<<endl;
 if(score<cur.score){
 if(abs(last-score)<.0000001*(1+score)){x=trial;break;}
 last=score;lambda=max(1.e-7,lambda*.529);x=trial;
 }else lambda*=3.85;
 if(lambda>1.e9)break;}
 return x;}
inline void write(ostream&o,V v){o<<"{"<<v.x<<"f,"<<v.y<<"f,"<<v.z<<"f}";}
}

