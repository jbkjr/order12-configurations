// Generate subsets up to equivalence for the deleted-set argument.
#include <algorithm>
#include <array>
#include <cassert>
#include <bit>
#include <cstdint>
#include <iostream>
#include <map>
#include <set>
#include <numeric>
#include <vector>
extern "C" {
#include <nauty/nauty.h>
}
#ifdef NDEBUG
#error "enable assertions"
#endif
using std::array;using std::vector;using std::map;using std::iota;using std::find_if;using std::stable_partition;using std::cerr;using std::cout;using std::endl;using std::countr_zero;
using U=uint64_t;
using P=array<int,4>;
constexpr int N=80, W=SETWORDSNEEDED(80);
constexpr U maskbit(int i){return U{1}<<i;}
using Key=array<U,40>;
struct C {
 U mask;
 array<int,N> p;
};
int main(int argc,char **argv){
 int upto=argc==2?atoi(argv[1]):10;
 vector<P> V;
 for(int i=1;i<81;i++){
  P x={i/27,i/9%3,i/3%3,i%3};
  if(*find_if(x.begin(),x.end(),[](int k){return k;})==1)V.push_back(x);
 }
 assert(V.size()==40);
 graph A[W*N],B[W*N];
 DEFAULTOPTIONS_GRAPH(opt);opt.getcanon=TRUE;opt.defaultptn=FALSE;
 EMPTYGRAPH(A,W,N);
 array<U,40> planes{};
 for(int i=0;i<40;i++)for(int j=0;j<40;j++)if(std::inner_product(V[i].begin(),V[i].end(),V[j].begin(),0)%3==0){
   ADDONEEDGE(A,i,j+40,W);planes[j]|=maskbit(i);
 }
 std::set<U> lines;
 for(U h:planes)for(U g:planes)if(h!=g)lines.insert(h&g);
 assert(lines.size()==130);
 vector<U> stage{0};
 for(int k=1;k<=upto;k++){
    map<Key,C> reps;
    for(auto S:stage)for(int a=0;a<40;a++)if(!(S&maskbit(a))){
       U M=S|maskbit(a);
       C x{M,{}};
       auto&p=x.p;
       iota(p.begin(),p.end(),0);
       stable_partition(p.begin(),p.begin()+40,[&](int i){return M&maskbit(i);});
       int orb[N],cell[N];statsblk st;
       for(int i=0;i<N;i++)cell[i]=int(i!=k-1&&i!=39&&i!=79);
       densenauty(A,p.data(),cell,orb,&opt,&st,W,N,B);
       assert(!st.errstatus);
       Key key{};
       for(int j=0;j<40;j++){
         assert(p[j]<40&&p[j+40]>=40);
         for(int i=0;i<40;i++)if(planes[p[j+40]-40]&maskbit(p[i]))key[j]|=maskbit(i);
       }
       auto [it,ok]=reps.emplace(key,x);
       if(!ok){
           auto&z=it->second;
           int f[40]={};for(int i=0;i<40;i++)f[p[i]]=z.p[i];
           auto image=[&](U T){
             U R=0;for(;T;T&=T-1)R|=maskbit(f[countr_zero(T)]);
             return R;
           };
           assert(image(M)==z.mask);
           for(U l:lines)assert(lines.contains(image(l)));
       }
    }
    stage.clear();
    for(auto &[key,z]:reps){stage.push_back(z.mask);cout<<k<<" "<<z.mask<<"\n";}
    cerr<<k<<" "<<stage.size()<<endl;
 }
}
