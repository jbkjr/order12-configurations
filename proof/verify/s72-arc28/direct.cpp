// Unquotiented verification for the zero-sum mask 209871159.
// Input is the list of all lines with their original and visible labels.
#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <cassert>
#include <iostream>
#include <cstdint>
#include <vector>
#ifdef NDEBUG
#error assertions required
#endif
using namespace std;
using U=uint32_t;
using T=bitset<130>;
using B=bitset<848>;
using M=__uint128_t;
constexpr U all=(1u<<28)-1;
array<U,130> D;
array<T,12> original;
array<vector<int>,28> inc;
int fst(M m){
    assert(m);
    return uint64_t(m)?countr_zero(uint64_t(m)):64+countr_zero(uint64_t(m>>64));
}
struct Anchor{
    vector<T> full;
    vector<M> reduced;
    array<int,130> pos;
    array<B,93> hit;
    vector<B> overlaps;
    int nodes=0;
    M compact(const T& t){
        M r=0;
        for(int j=0;j<130;j++)if(t[j]){
            assert(pos[j]>=0 && pos[j]<93);r|=M(1)<<pos[j];
        }
        return r;
    }
    void prepare(int a){
        int n=0;pos.fill(-1);
        for(int j=0;j<130;j++)if(!(D[j]&D[a]))pos[j]=n++;
        assert(n==93 && full.size()==848);
        for(int i=0;i<848;i++){
            M r=compact(full[i]);reduced.push_back(r);
            for(;r;r&=r-1)hit[fst(r)].set(i);
        }
        for(M r:reduced){
            B mask;
            for(;r;r&=r-1)mask|=hit[fst(r)];
            overlaps.push_back(mask);
        }
    }
    // Each success removes exactly nine of the remaining lines.
    bool cover(M r,const B& live,int depth){
        if(++nodes>12000)return true; // count as a provisional pass
        if(depth==9 || !r)return depth==9 && !r;
        B choices;
        size_t best=849;
        for(M s=r;s;s&=s-1){
            auto b=hit[fst(s)]&live;
            auto count=b.count();
            if(!count)return false;
            if(count<best){best=count;choices=b;}
            if(count==1)break;
        }
        for(int i=0;i<848;i++)if(choices[i]){
            assert((r&reduced[i])==reduced[i]);
            if(cover(r^reduced[i],live&~overlaps[i],depth+1))return true;
        }
        return false;
    }
    bool test(T t){
        nodes=0;
        M removed=compact(t);
        B mask;mask.set();
        for(M r=removed;r;r&=r-1)mask&=~hit[fst(r)];
        return cover(((M(1)<<93)-1)^removed,mask,0);
    }
};
array<Anchor,130> tests;
vector<T> inner;
int outside;
void enumerate(U left,T picked,int k,bool arc){
    if(!left){
        if(k)return;
        if(arc)inner.push_back(picked);
        else{
            ++outside;
            for(int j=0;j<130;j++)if(picked[j]&&popcount(D[j])==3){
                T v=picked;v.reset(j);tests[j].full.push_back(v);
            }
        }
        return;
    }
    if(popcount(left)<k || popcount(left)>k*(arc?3:4))return;
    int p=countr_zero(left);
    for(int i:inc[p])if((left&D[i])==D[i] && (!arc||popcount(D[i])<=3)){
        T t=picked;t.set(i);
        enumerate(left^D[i],t,k-1,arc);
    }
}
int main(){
    array<U,28> peers{};
    array<int,5> counts{};
    for(int j=0;j<130;++j){
        U x,y;cin>>x>>y;
        assert(cin && x && x<=all && y<4096 && popcount(x)+popcount(y)==4);
        D[j]=x;++counts[popcount(x)];
        for(U z=x;z;z&=z-1){
            int p=countr_zero(z);inc[p].push_back(j);
            assert(!(peers[p]&x));peers[p]|=x^(1u<<p);
        }
        for(U z=y;z;z&=z-1)original[countr_zero(z)].set(j);
    }
    int extra;assert(!(cin>>extra)&&cin.eof());
    for(int p=0;p<28;p++)assert(inc[p].size()==13 && peers[p]==(all^(1u<<p)));
    for(auto x:original)assert(x.count()==13);
    assert((counts==array<int,5>{0,16,18,72,24}));
    enumerate(all,{},10,false);
    enumerate(all,{},13,true);
    assert(outside==10692 && inner.size()==67032);
    for(int j=0;j<130;j++)if(popcount(D[j])==3)tests[j].prepare(j);
    int dead=0,controls=0,provisional=0,undecided=0,nt=0;
    long long nodes=0;
    for(auto t:inner){
        bool orig=find(original.begin(),original.end(),t)!=original.end(),excluded=false;
        for(int j=0;j<130;j++)if(t[j] && popcount(D[j])==3){
            T b=t;b.reset(j);
            bool possible=tests[j].test(b);
            nt++;nodes+=tests[j].nodes;
            provisional+=tests[j].nodes>12000;
            if(orig)assert(possible && tests[j].nodes<=12000);
            if(!possible){excluded=true;break;}
        }
        if(orig)controls++;
        else if(excluded)dead++;
        else undecided++;
    }
    cout<<"outside "<<outside<<" inner "<<inner.size()<<" original "<<controls<<" excluded "<<dead
        <<" unresolved "<<undecided<<" tests "<<nt<<" capped "<<provisional<<" nodes "<<nodes<<endl;
    assert(controls==12 && dead==67020 && !undecided && !provisional);
}
