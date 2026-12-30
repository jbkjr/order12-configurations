#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>

#ifdef NDEBUG
#error Assertions required
#endif
using Word=std::uint64_t;
using Names=__uint128_t;
constexpr int slots=10;

int first(Names mask) {
    assert(mask);
    auto low=static_cast<Word>(mask);
    return low?std::countr_zero(low):64+std::countr_zero(static_cast<Word>(mask>>64));
}

class Cover {
    using Bits=std::vector<Word>;
    std::array<Bits,128> hit;
    std::vector<Bits> conflicts;
    std::array<Bits,slots+1> enabled;
    std::vector<Names> rows;
    std::array<int,slots> chosen{};
    Names universe;
    std::size_t width;
public:
    std::uint64_t nodes=0;
    Cover(Names target,std::vector<Names> choices)
        : rows(std::move(choices)),universe(target),width((rows.size()+63)/64) {
        for(auto &v:hit)v.resize(width);
        for(auto &v:enabled)v.resize(width);
        conflicts.resize(rows.size());
        for(int r=0;r<static_cast<int>(rows.size());++r){
            assert(rows[r] && (rows[r]&universe)==rows[r]);
            Word b=Word{1}<<(r%64);
            enabled[0][r/64]|=b;
            for(auto mask=rows[r];mask;mask&=mask-1)hit[first(mask)][r/64]|=b;
        }
    }

    const Bits& conflict(int r) {
        auto &answer=conflicts[r];
        if(answer.empty()){
            answer.resize(width);
            for(auto s=rows[r];s;s&=s-1)
                for(std::size_t w=0;w<width;++w)answer[w]|=hit[first(s)][w];
        }
        return answer;
    }

    bool search(Names left,int depth){
        ++nodes;
        if(!left)return depth==slots;
        if(depth==slots)return false;
        int pivot=-1;
        int minimum=std::numeric_limits<int>::max();
        for(auto mask=left;mask;mask&=mask-1){
            int j=first(mask);
            int options=0;
            for(std::size_t w=0;w<width;++w)
                options+=std::popcount(enabled[depth][w]&hit[j][w]);
            if(!options)return false;
            if(options<minimum){minimum=options;pivot=j;}
        }
        assert(pivot>=0);
        for(std::size_t w=0;w<width;++w)
            for(auto avail=enabled[depth][w]&hit[pivot][w];avail;avail&=avail-1){
                int row=static_cast<int>(64*w+std::countr_zero(avail));
                assert((rows[row]&left)==rows[row]);
                chosen[depth]=row;
                const auto &blocked=conflict(row);
                for(std::size_t h=0;h<width;++h)
                    enabled[depth+1][h]=enabled[depth][h]&~blocked[h];
                if(search(left^rows[row],depth+1))return true;
            }
        return false;
    }

    bool exists(){
        bool found=search(universe,0);
        if(found){
            Names seen=0;
            std::cout<<"witness rows";
            for(int r:chosen){
                assert(!(seen&rows[r]));
                seen|=rows[r];
                std::cout<<" "<<r;
            }
            assert(seen==universe);
            std::cout<<"\n";
        }
        return found;
    }
};

Names mask(){
    Word low,high;
    std::cin>>low>>high;
    assert(std::cin);
    return (Names(high)<<64)|low;
}

int main(){
    int names;
    std::cin>>names;
    assert(std::cin&&0<names&&names<128);
    Names demand=mask();
    assert(demand==(Names{1}<<names)-1);
    for(int i=0;i<2;++i){
        int n;
        std::cin>>n;
        assert(n==(i==0?4799:5045));
        std::vector<Names> rows;
        for(int j=0;j<n;++j)rows.push_back(mask());
        Cover check(demand,std::move(rows));
        bool outcome=check.exists();
        assert(outcome==(i==1));
        std::cout<<(i?"unrestricted":"d<=2")<<" rows "<<n<<" nodes "<<check.nodes
                 <<" cover "<<(outcome?"yes":"no")<<"\n";
    }
    std::cin>>std::ws;
    assert(std::cin.eof());
}
