#include "Strip.h"
#include "Butterfly.h"
#include <cassert>
#include <cstdio>
#include <random>
using namespace spectrum;
int main(){
 std::mt19937 rnd(987);
 std::uniform_real_distribution<float> d(-1,1);
 for(int n=4;n<=8192;n*=2){
  std::vector<Complex>a(n),b(n),w(n);
  for(auto p:{&a,&b,&w})for(auto& x:*p)x={d(rnd),d(rnd)};
  auto c=a,f=b;
  scalar(a.data(),b.data(),w.data(),n);
  chooseStage()(c.data(),f.data(),w.data(),n);
  for(int i=0;i<n;i++){assert(abs(a[i]-c[i])<1e-5);assert(abs(b[i]-f[i])<1e-5);}
 }
 Engine e;Settings s;Strip q;
 for(int sec:{300,60,30,10}){
 assert(e.reset(48000,2,1024,sec));printf("%d seconds: %zu bytes\n",sec,e.historyBytes());
 assert(e.historyBytes()<=32*1024*1024);
 }
 for(int h:{540,1080,2160}){
 q.configure(h*16/9,h);q.update(e,s,true);
 assert(q.data.size()==size_t(q.W)*q.H);
 assert(std::all_of(q.data.begin(),q.data.end(),[](auto n){return n==0;}));
 std::vector<float> p(256*2*12,.3f);
 e.push(p.data(),p.size());q.update(e,s,false);
 assert(q.rows>0&&q.data.size()==size_t(q.W)*q.rows);
 auto before=q.lut;
 s.palette=(s.palette+1)%4;q.update(e,s,false);
 assert(q.rows==0&&before!=q.lut&&q.paletteDirty);
 assert(e.reset(48000,2,1024,10));
 }
 printf("FFT stages, history, palette and resolution OK. SIMD %s\n", chooseStage()==scalar?"off":"on");
}
