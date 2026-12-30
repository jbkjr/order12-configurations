#include <algorithm>
#include <bit>
#include <array>
#include <cassert>
#include <iostream>
#include <vector>
#include <cstdint>
#ifdef NDEBUG
#error assertions required
#endif
using namespace std;
using M=__uint128_t;
int wt(M a){return popcount((uint64_t)a)+popcount((uint64_t)(a>>64));}
int lo(M a){assert(a);return uint64_t(a)?countr_zero(uint64_t(a)):64+countr_zero(uint64_t(a>>64));}
M B(int i){assert(0<=i&&i<128);return M(1)<<i;}
vector<M> row;
uint64_t tr[128]; int n;
void read(){
 cin>>n;assert(n==121);
 for(int i=0;i<n;++i)cin>>tr[i];
 int a;while(cin>>a){
 M r=0;uint64_t visible=0;
 for(int k=0;k<a;++k){int t;cin>>t;assert(cin&&t<n&&!(visible&tr[t]));r|=B(t);visible|=tr[t];}
 assert(wt(r)==a&&(r&255));
 row.push_back(r);}
 assert(cin.eof());
}
struct Solver {
 using Layer=vector<uint64_t>;
 int width;M need=0;
 vector<int> ids;vector<M> pats;
 array<Layer,128> hit;
 array<Layer,11> active;
 vector<Layer> killed;
 array<int,10> pick{};
 long long nodes=0;bool witness=false;
 void init(int c){
  for(int j=0;j<n;j++)if(!(tr[c]&tr[j]))need|=B(j);
  for(int r=0;r<int(row.size());++r)if(row[r]&B(c)){
   ids.push_back(r);pats.push_back(row[r]^B(c));assert(!(pats.back()&~need));}
  width=(ids.size()+63)/64;
  for(auto &v:hit)v.assign(width,0);
  for(auto &v:active)v.assign(width,0);
  killed.assign(ids.size(),Layer(width));
  for(int r=0;r<int(ids.size());r++){
    uint64_t b=1ULL<<(r%64);active[0][r/64]|=b;
    for(M m=pats[r];m;m&=m-1)hit[lo(m)][r/64]|=b;
  }
  for(int r=0;r<int(ids.size());r++)for(M m=pats[r];m;m&=m-1){
    auto &v=hit[lo(m)];
    for(int i=0;i<width;i++)killed[r][i]|=v[i];
  }
 }
 void go(M rem,int d){
  ++nodes;
  if(d==10||!rem){
    if(!rem&&d==10){witness=true;}
    return;
  }
  int a=-1,small=ids.size()+1;
  for(M m=rem;m;m&=m-1){
    int z=lo(m),t=0;
    for(int i=0;i<width;i++)t+=popcount(active[d][i]&hit[z][i]);
    if(!t)return;
    if(t<small){small=t;a=z;if(t==1)break;}
  }
  assert(a>=0);
  for(int i=0;i<width;i++)for(uint64_t mask=hit[a][i]&active[d][i];mask;mask&=mask-1){
    int r=64*i+countr_zero(mask);
    for(int j=0;j<width;j++)active[d+1][j]=active[d][j]&~killed[r][j];
    pick[d]=ids[r];
    go(rem^pats[r],d+1);
    if(witness)return;
  }
 }
};
int main(int argc,char**argv){
 assert(argc==2);
 bool raw=string(argv[1])=="control";
 assert(raw||string(argv[1])=="split");
 read();
 assert(tr[4]==((1ULL<<17)|(1ULL<<25)|(1ULL<<36)) && tr[120]==1ULL<<11);
 Solver s;s.init(4);
 assert(s.ids.size()==row.size() && row.size()==(raw?5045:4799));
 s.go(s.need,0);
 cout<<argv[1]<<" rows "<<row.size()<<" nodes "<<s.nodes<<" solution "<<s.witness;
 if(s.witness){
  M left=s.need;
  for(int r:s.pick){
    auto p=row[r]^B(4);
    assert((p&left)==p);
    left^=p;
    cout<<" "<<r;
  }
  assert(!left);
 }
 cout<<endl;
 assert(s.witness==raw);
}
