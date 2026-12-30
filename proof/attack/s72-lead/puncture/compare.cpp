// Reduce the lifted supports using checked point bijections.
#include <algorithm>
#include <cassert>
#include <numeric>
#include <vector>
#include <iostream>
#include <cstdint>
#include <map>
#include <array>
#include <bit>
extern "C" {
#include <nauty/nauty.h>
}
#ifdef NDEBUG
#error assertions needed
#endif
using U=uint64_t;
using Table=std::vector<U>;
constexpr int M=162, W=SETWORDSNEEDED(M);
using Order=std::array<int,M>;
struct Saved { Table raw; Order p; int id; };
Table change(const Table& lines,const Order& f,int m) {
    Table result;
    for(auto l:lines) {
        U q=0;
        for(int j=0;j<m;j++)if(l>>j&1)q|=U(1)<<f[j];
        result.push_back(q);
    }
    std::sort(result.begin(),result.end());
    return result;
}
int main() {
    DEFAULTOPTIONS_GRAPH(opt); opt.getcanon=TRUE; opt.defaultptn=FALSE;
    std::map<Table,Saved> reps;
    int n=0,m,b; U deleted;
    while(std::cin>>deleted>>m>>b){
        assert(30<=m && m<=32 && 127<=b && b<=130);
        Table t(b);for(auto &l:t)std::cin>>l;
        assert(std::cin && std::is_sorted(t.begin(),t.end()));
        const int N=m+b, w=SETWORDSNEEDED(N);
        graph A[M*W],B[M*W]; EMPTYGRAPH(A,w,N);
        int orb[M],cell[M];statsblk st;
        Order p{};std::iota(p.begin(),p.end(),0);
        for(int j=0;j<N;j++)cell[j]=int(j!=m-1 && j!=N-1);
        std::array<U,32> peers{}; std::array<int,32> degree{};
        U all=(U(1)<<m)-1;
        for(int j=0;j<b;j++){
            U l=t[j]; assert(l<=all && 2<=std::popcount(l) && std::popcount(l)<=4);
            for(int x=0;x<m;x++)if(l>>x&1){
                assert(!(l&peers[x])); peers[x]|=l^(U(1)<<x); degree[x]++;
                ADDONEEDGE(A,x,m+j,w);
            }
        }
        for(int x=0;x<m;x++)assert(degree[x]==13 && peers[x]==(all^(U(1)<<x)));
        densenauty(A,p.data(),cell,orb,&opt,&st,w,N,B);
        assert(!st.errstatus);
        Order rank{};U used=0;
        for(int i=0;i<m;i++) {
            assert(p[i]>=0 && p[i]<m);rank[p[i]]=i;used|=U(1)<<p[i];
        }
        assert(used==all);
        auto [it,fresh]=reps.emplace(change(t,rank,m),Saved{t,p,n});
        const auto& z=it->second;
        Order f{};
        for(int i=0;i<m;i++) f[p[i]]=z.p[i];
        assert(change(t,f,m)==z.raw);
        std::cout<<n<<" "<<deleted<<" "<<m<<" "<<z.id<<" "<<fresh<<"\n";
        if(fresh){
            std::cerr<<n<<" "<<m<<" "<<b;
            for(auto q:t)std::cerr<<" "<<q;
            std::cerr<<"\n";
        }
        ++n;
    }
    assert(n==1120 && std::cin.eof());
}
