#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
#ifdef NDEBUG
#error assertions required
#endif
using namespace std;
using M=__uint128_t;
using W=uint64_t;
using V=vector<W>;
M bit(int i){assert(i>=0&&i<127);return M(1)<<i;}
int first(M v){assert(v);return W(v)?countr_zero(W(v)):64+countr_zero(W(v>>64));}
int wt(M v){return popcount(W(v))+popcount(W(v>>64));}
const W visible=(W(1)<<40)-1-554126303519ULL;
array<W,127> tr{};
vector<M> rows;
void read(){
 int n=-1;cin>>n;assert(cin&&n==127);
 for(auto&v:tr){cin>>v;assert(cin&&v&&!(v&~visible)&&popcount(v)<=4);}
 int k;
 while(cin>>k){
  assert(k>=7&&k<=13);
  M r=0;W left=visible;
  for(int j=0;j<k;j++){int t=-1;cin>>t;assert(cin&&0<=t&&t<127&&!(tr[t]&~left));left^=tr[t];r|=bit(t);}
  assert(!left&&wt(r)==k);rows.push_back(r);
 }
 assert(cin.eof()&&rows.size()==65040);
 auto sorted=rows;sort(sorted.begin(),sorted.end());assert(adjacent_find(sorted.begin(),sorted.end())==sorted.end());
}
using Choice=array<int,9>;
vector<Choice> resolutions;
struct Deck{
 int anchor,width,target; M need=0;
 vector<int> ids;
 vector<M> parts;
 array<V,127> by_name;
 V all;
 vector<V> intersects,level;
 Choice current{};
 long long nodes=0;
 Deck(int a):anchor(a),target(13-popcount(tr[a])){
  assert(target==9||target==10);
  for(int i=0;i<127;i++)if(!(tr[i]&tr[a]))need|=bit(i);
  for(int i=0;i<int(rows.size());i++)if(rows[i]&bit(a)){
    M p=rows[i]^bit(a);
    assert(p&&!(p&~need));ids.push_back(i);parts.push_back(p);
  }
  width=(ids.size()+63)/64;
  for(auto& v:by_name)v.assign(width,0);
  all.assign(width,0);intersects.assign(ids.size(),V(width));level.assign(target+1,V(width));
  for(int i=0;i<int(ids.size());i++){
    W b=W(1)<<(i%64);all[i/64]|=b;
    for(M z=rows[ids[i]];z;z&=z-1)by_name[first(z)][i/64]|=b;
  }
  for(int i=0;i<int(ids.size());i++)for(M z=parts[i];z;z&=z-1){
    auto& a=by_name[first(z)];
    for(int w=0;w<width;w++)intersects[i][w]|=a[w];
  }
  level[0]=all;
 }
 bool search(M rem,int d,bool enumerate){
  nodes++;
  if(!rem || d==target){
    if(rem||d!=target)return false;
    if(!enumerate)return true;
    assert(target==9);resolutions.push_back(current);return false;
  }
  int best=ids.size()+1,col=-1;
  for(M z=rem;z;z&=z-1){
    int j=first(z),count=0;
    for(int w=0;w<width;w++)count+=popcount(by_name[j][w]&level[d][w]);
    if(!count)return false;
    if(count<best){best=count;col=j;if(count==1)break;}
  }
  assert(col>=0);
  for(int w=0;w<width;w++)for(W z=by_name[col][w]&level[d][w];z;z&=z-1){
    int i=64*w+countr_zero(z);
    assert(!(parts[i]&~rem));
    if(enumerate)current[d]=i;
    for(int j=0;j<width;j++)level[d+1][j]=level[d][j]&~intersects[i][j];
    if(search(rem^parts[i],d+1,enumerate))return true;
  }
  return false;
 }
 V reject(M r)const{
  V forbid(width),seen(width);
  for(M z=r;z;z&=z-1){
    auto& t=by_name[first(z)];
    for(int w=0;w<width;w++){forbid[w]|=seen[w]&t[w];seen[w]|=t[w];}
  }
  // Check every forbidden bit by direct intersection, including the
  // convention that the identical row can be reused at the same point.
  for(int i=0;i<int(ids.size());i++){
    M t=rows[ids[i]];
    if(r==t)forbid[i/64]&=~(W(1)<<(i%64));
    assert(bool((forbid[i/64]>>(i%64))&1)==(r!=t && wt(r&t)>=2));
  }
  return forbid;
 }
};
int main(){
 read();
 Deck A(0);
 assert(A.ids.size()==1917&&wt(A.need)==78);
 A.search(A.need,0,true);
 cout<<"first 72 resolutions "<<resolutions.size()<<" nodes "<<A.nodes<<endl;
 assert(resolutions.size()==1359357);
 for(int a:{40,42,43,44,5}){
  Deck D(a);
  vector<V> bad;
  for(int i:A.ids)bad.push_back(D.reject(rows[i]));
  auto old=resolutions.size();size_t retained=0;
  for(const auto& p:resolutions){
   D.level[0]=D.all;
   for(int i:p)for(int w=0;w<D.width;w++)D.level[0][w]&=~bad[i][w];
   if(D.search(D.need,0,false))resolutions[retained++]=p;
  }
  resolutions.resize(retained);
  cout<<"next "<<a<<" slots "<<D.target<<" candidates "<<D.ids.size()<<" before "<<old<<" after "<<retained<<" nodes "<<D.nodes<<endl;
 }
 if(!resolutions.empty())return 2;
 cout<<"EXCLUDED"<<endl;
}
