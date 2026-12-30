// Test a triangle of four-point anchors on each lifted table.
#define TWO30_LIBRARY
#include "../../../verify/s72-two30/verifier.cpp"

bool any_edge(const Graph& g) {
    return std::any_of(g.begin(),g.end(),[](const auto& r){return !r.empty();});
}

int test(const Design& whole, std::array<int,3> roots) {
    auto [i,j,k]=roots;
    auto a=whole.blocks[i], b=whole.blocks[j], c=whole.blocks[k];
    assert((a&b) && (b&c) && (a&c) && !(a&b&c));
    // The three anchors meet each other, so at most 127 of the 130
    // blocks are eligible in at least one of their partitions.
    Design d{};
    d.support=whole.support;
    for(auto l:whole.blocks)if(!(l&a) || !(l&b) || !(l&c)){
        int id=d.blocks.size();d.blocks.push_back(l);
        for(Mask s=l;s;)d.incident[take(s)]|=bit(id);
    }
    int n=d.blocks.size();assert(n<=127);
    d.blocks.insert(d.blocks.end(),{a,b,c});
    for(auto l:d.blocks){
        Mask allowed=bit(n)-1;
        while(l)allowed&=~d.incident[take(l)];
        d.disjoint.push_back(allowed);
    }
    std::cout<<"anchors "<<i<<" "<<j<<" "<<k<<std::endl;
    auto A=enumerate(d,n,12);
    if(A.resolutions.empty())return 1;
    auto B=enumerate(d,n+1,12);
    if(B.resolutions.empty())return 1;
    auto ab=edges(A,B,false);
    if(!any_edge(ab))return 2;
    auto C=enumerate(d,n+2,12);
    if(C.resolutions.empty())return 1;
    auto ac=edges(A,C,false);
    if(!any_edge(ac))return 2;
    auto bc=edges(B,C,false);
    if(!any_edge(bc))return 2;
    auto z=triangles(ab,ac,bc);
    std::cout<<"triangles "<<z<<std::endl;
    return z==0 ? 3:4;
}

int main(){
    int id,m,b;
    int checked=0;
    while(std::cin>>id>>m>>b){
        assert(30<=m && m<=32 && 127<=b && b<=130);
        Design whole{};
        whole.support=bit(m)-1;
        std::array<Mask,32> peers{};
        std::array<int,32> degree{};
        for(int i=0;i<b;i++){
            std::uint64_t l;std::cin>>l;
            assert(std::cin && l<=whole.support && 2<=weight(l) && weight(l)<=4);
            for(Mask s=l;s;){
                int v=take(s);
                assert(!(peers[v]&l));peers[v]|=l^bit(v);
                ++degree[v];
            }
            whole.blocks.push_back(l);
        }
        for(int i=0;i<m;i++)assert(degree[i]==13 && peers[i]==(whole.support^bit(i)));
        auto roots=choose_roots(whole,4);
        std::cout<<"start "<<id<<" "<<m<<std::endl;
        int result=test(whole,roots);
        std::cout<<"verdict "<<id<<" "<<m<<" "<<result<<std::endl;
        if(result==4)return 1;
        ++checked;
    }
    assert(std::cin.eof() && checked==181);
}
