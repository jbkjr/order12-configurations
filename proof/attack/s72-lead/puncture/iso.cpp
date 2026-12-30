// An explicit bijection check for every proposed reduction of a 30-point deck.
#include <cstdint>
#include <cassert>
#include <array>
#include <algorithm>
#include <bit>
#include <iostream>
#include <numeric>
#include <map>
extern "C" {
#include <nauty/nauty.h>
}
#ifdef NDEBUG
#error requires assertions
#endif
using U=uint32_t;
using Deck=std::array<U,127>;
constexpr int N=157, W=SETWORDSNEEDED(N);
struct Entry {
    int id;
    Deck raw;
    std::array<int,N> p;
};
int main(){
    DEFAULTOPTIONS_GRAPH(opt);opt.getcanon=TRUE;opt.defaultptn=FALSE;
    std::map<Deck,Entry> refs;
    int k,count=0;
    while(std::cin>>k){
        Entry e{};
        e.id=k;
        for(auto&m:e.raw)std::cin>>m;
        assert(std::cin && std::is_sorted(e.raw.begin(), e.raw.end()) && k==count);
        graph A[W*N],B[W*N];
        EMPTYGRAPH(A,W,N);
        int orb[N],cell[N];statsblk st;
        auto&p=e.p;
        std::iota(p.begin(),p.end(),0);
        for(int i=0;i<N;i++)cell[i]=int(i!=29 && i!=156);
        for(int i=0;i<127;i++){
            assert(e.raw[i] && e.raw[i]<(1u<<30));
            for(int j=0;j<30;j++)if(e.raw[i]>>j&1)ADDONEEDGE(A,j,i+30,W);
        }
        densenauty(A,p.data(),cell,orb,&opt,&st,W,N,B);
        assert(!st.errstatus);
        Deck can{};
        for(int j=0;j<30;j++){
            assert(p[j]<30);
            for(int i=0;i<127;i++)if(e.raw[i]>>p[j]&1)can[i]|=1u<<j;
        }
        std::sort(can.begin(),can.end());
        auto [it,fresh]=refs.emplace(can,e);
        if(!fresh){
            const auto&y=it->second;
            std::array<int,30> f{};
            for(int j=0;j<30;j++)f[p[j]]=y.p[j];
            Deck checked{};
            for(int i=0;i<127;i++)for(int j=0;j<30;j++)if(e.raw[i]>>j&1)checked[i]|=1u<<f[j];
            std::sort(checked.begin(),checked.end());
            assert(checked==y.raw);
        }
        std::cout<<k<<" "<<it->second.id<<" "<<fresh<<"\n";
        count++;
    }
    assert(std::cin.eof()&&count==42);
}
