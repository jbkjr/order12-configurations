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
M bit(int i){assert(i>=0&&i<128);return M(1)<<i;}
int first(M v){assert(v);return W(v)?countr_zero(W(v)):64+countr_zero(W(v>>64));}
int wt(M v){return popcount(W(v))+popcount(W(v>>64));}
#include <numeric>
#include <ctime>
const int maxN=128;
W visible;int n;
array<W,maxN> tr{};
vector<M> rows;
array<vector<int>,32> by;
int uniqueName[32];
int order[32];
int miss;
void gen(W left,M used,int k){
 if(!left){if(k<=miss)rows.push_back(used);return;}
 if(popcount(left)>k*4)return;
 int x=*find_if(order,order+popcount(visible),[&](int j){return left>>j&1;});
 for(int i:by[x])if(!(tr[i]&~left))gen(left^tr[i],used|bit(i),k-1);
 if(by[x].size()<13)gen(left^(W(1)<<x),used|(uniqueName[x]>=0?bit(uniqueName[x]):0),k-1);
}
int setup(int pts,int size){
 assert(pts<=31&&pts>=26&&size>0&&size<=128);
 visible=(W(1)<<pts)-1;n=size;
 for(auto& u:by)u.clear();
 W covered[32]{};
 for(int j=0;j<size;j++){
   cin>>tr[j];assert(cin&&popcount(tr[j])>=2&&popcount(tr[j])<=4&&!(tr[j]&~visible));
   for(W v=tr[j];v;v&=v-1){
      int x=countr_zero(v);
      assert(!(covered[x]&tr[j]));
      covered[x]|=tr[j]^(W(1)<<x);
      by[x].push_back(j);
   }
 }
 int total=n;
 for(int i=0;i<pts;i++){
   assert(by[i].size()<=13&&covered[i]==(visible^(W(1)<<i)));
   total+=13-int(by[i].size());
   uniqueName[i]=-1;
   if(by[i].size()==12&&n<128){tr[n]=W(1)<<i;uniqueName[i]=n++;}
   order[i]=i;
 }
 assert(total<=130);
 stable_sort(order,order+pts,[](int a,int b){return by[a].size()>by[b].size();});
 rows.clear();miss=130-total;gen(visible,0,10);
 return total;
}
#ifdef __aarch64__
#include <arm_neon.h>
#endif
using Word=uint64_t;
int intersect_count(const Word* a, const Word* b, int width) {
#ifdef __aarch64__
    assert(width<=8000);
    uint16x8_t counts = vdupq_n_u16(0);
    int i = 0;
    for (; i + 1 < width; i += 2) {
        const auto mask = vandq_u64(vld1q_u64(a + i), vld1q_u64(b + i));
        counts = vpadalq_u8(counts, vcntq_u8(vreinterpretq_u8_u64(mask)));
    }
    return vaddlvq_u16(counts) + (i < width ? std::popcount(a[i] & b[i]) : 0);
#else
    int count = 0;
    for (int i = 0; i < width; ++i) {
        count += std::popcount(a[i] & b[i]);
    }
    return count;
#endif
}

using Choice=array<int,9>;
vector<Choice> resolutions;
struct Deck{
 int anchor,width,target; M need=0;
 vector<int> ids;
 vector<M> parts;
 array<V,128> by_name;
 V all;
 vector<V> intersects,level;
 Choice current{};
 long long nodes=0,cap=500000;bool broke=false;
 Deck(int a):anchor(a),target(13-popcount(tr[a])){
  assert(target==9||target==10);
  for(int i=0;i<n;i++)if(!(tr[i]&tr[a]))need|=bit(i);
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
  if(++nodes>cap){broke=true;return true;}
  if(!rem || d==target){
    if(rem||d!=target)return false;
    if(!enumerate)return true;
    assert(target==9);resolutions.push_back(current);return false;
  }
  if(d+1==target){
    auto &p=by_name[first(rem)];
    for(int w=0;w<width;w++)for(W z=p[w]&level[d][w];z;z&=z-1){
       int i=64*w+countr_zero(z);
       if(parts[i]!=rem)continue;
       if(!enumerate)return true;
       assert(d==8);current[d]=i;resolutions.push_back(current);
       if(resolutions.size()>=5500000){broke=true;return true;}
    }
    return false;
  }
  int best=ids.size()+1,col=-1;
  for(M z=rem;z;z&=z-1){
    int j=first(z),count=0;
    count=intersect_count(by_name[j].data(),level[d].data(),width);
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

// Given a first resolution, enumerate a complete small domain of another
// anchor. Test every row of the two chosen resolutions against all later roots.
void filter(Deck& D,const vector<int>& R){
 D.level[0]=D.all;
 for(int id:R){
   V v=D.reject(rows[id]);
   for(int j=0;j<D.width;j++)D.level[0][j]&=~v[j];
 }
 D.broke=false;D.nodes=0;
}
vector<int> expand(const Deck& D,const Choice& C){
 vector<int> out;
 for(auto i:C)out.push_back(D.ids.at(i));
 return out;
}
bool certify(const vector<int>& R, const vector<int>& roots, int a){
 vector<vector<int>> options;
 int chosen=-1;
 for(int b:roots)if(b!=a){
   Deck D(b);D.cap=500000;
   filter(D,R);resolutions.clear();D.search(D.need,0,true);
   if(D.broke)continue;
   assert(!resolutions.empty());
   if(chosen<0||resolutions.size()<options.size()){
       options.clear();chosen=b;
       for(auto &c:resolutions)options.push_back(expand(D,c));
       if(options.size()==1)break;
   }
 }
 cout<<" second "<<chosen<<" choices "<<options.size();
 if(chosen<0)return false;
 for(int b:roots)if(b!=a&&b!=chosen&&!options.empty()){
   Deck D(b);D.cap=250000;
   size_t remaining=0;int kept=0;
   for(auto &c:options){
     auto t=R;t.insert(t.end(),c.begin(),c.end());
     filter(D,t);
     if(D.search(D.need,0,false))options[remaining++]=c;
     kept+=D.broke;
   }
   options.resize(remaining);
   cout<<" "<<b<<":"<<remaining;
   if(kept)cout<<" limits="<<kept;
 }
 return options.empty();
}
int main(int argc,char**argv){
 long long k=0;int m,q,lim=argc>=2?atoi(argv[1]):500000;
 assert(lim>0);
 while(cin>>k>>m>>q){
  auto t=clock();
  int total=setup(m,q);
  vector<int> cand(n,0),roots;
  for(auto r:rows)for(M t=r;t;t&=t-1)cand[first(t)]++;
  for(int i=0;i<n;i++)if(popcount(tr[i])==4)roots.push_back(i);
  stable_sort(roots.begin(),roots.end(),[&](int a,int b){return cand[a]<cand[b];});
  assert(roots.size()>1);int a=roots.front();
  Deck A(a);A.cap=lim;
  resolutions.clear();A.search(A.need,0,true);
  cout<<k<<" names "<<n<<" total "<<total<<" rows "<<rows.size()<<" root "<<a<<" size "<<cand[a]<<" nodes "<<A.nodes<<" covers "<<resolutions.size();
  if(!A.broke && resolutions.size()>256){
    vector<long long> rates(n,0);
    for(int b:roots)if(b!=a){
      Deck D(b); D.cap=3000;
      vector<V> bad(A.ids.size());
      int dead=0; long long tries=0;
      for(int l=0;l<48;l++){
        const Choice &p=resolutions[(2*l+1)*resolutions.size()/96];
        D.level[0]=D.all;
        for(int i:p){
          if(bad[i].empty())bad[i]=D.reject(rows[A.ids[i]]);
          for(int w=0;w<D.width;w++)D.level[0][w]&=~bad[i][w];
        }
        D.nodes=0;D.broke=false;
        if(!D.search(D.need,0,false))++dead;
        tries+=D.nodes;
      }
      rates[b]=1000000LL*dead/(tries+48);
    }
    stable_sort(roots.begin(),roots.end(),[&](int i,int j){return rates[i]>rates[j];});
  }
  long long work=0,hits=0;
  if(!A.broke)for(int b:roots){
   if(b==a||resolutions.empty())continue;
   Deck D(b);D.cap=20000;vector<V> bad(A.ids.size());size_t live=0;
   for(auto &p:resolutions){
    D.level[0]=D.all;
    for(int i:p){
     if(bad[i].empty())bad[i]=D.reject(rows[A.ids[i]]);
     for(int w=0;w<D.width;w++)D.level[0][w]&=~bad[i][w];
    }
    D.nodes=0;D.broke=false;
    if(D.search(D.need,0,false))resolutions[live++]=p;
    hits+=D.broke;work+=D.nodes;
   }
   resolutions.resize(live);cout<<" "<<b<<":"<<live;
   if(work>720000000)break;
  }
  assert(!A.broke && !hits);
  vector<Choice> joint; joint.swap(resolutions);
  cout<<" pairwise_remaining "<<joint.size()<<endl;
  int left=0;
  for(int i=0;i<int(joint.size());i++){
    auto R=expand(A,joint[i]);
    cout<<"residual "<<i;
    if(!certify(R,roots,a))left++;
    cout<<endl;
  }
  cout<<"joint_left "<<left<<" tests "<<work<<" kept_limits "<<hits<<" result "<<(left==0?"excluded":"pending")<<" cpu "<<double(clock()-t)/CLOCKS_PER_SEC<<endl;
 }
 assert(cin.eof());
}
