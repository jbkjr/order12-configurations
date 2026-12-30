#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <set>
#include <unordered_map>
#include <vector>
#ifdef __aarch64__
#include <arm_neon.h>
#endif
#ifdef NDEBUG
#error Assertions required
#endif

using W=std::uint64_t;
using M=__uint128_t;
using CoverRows=std::array<int,9>;
constexpr int num_points=26, slots=9;
constexpr W full=(W{1}<<num_points)-1;
constexpr std::array<W,3> priority{4311759359,59391,4311759807};

M bit(int i){assert(0<=i&&i<128);return M{1}<<i;}
int first(M value){
    assert(value);
    return static_cast<W>(value)?std::countr_zero(static_cast<W>(value)):
        64+std::countr_zero(static_cast<W>(value>>64));
}
int weight(M value){return std::popcount(W(value))+std::popcount(W(value>>64));}

struct Hash {
    std::size_t operator()(M value) const {
        return W(value)^std::rotl(W(value>>64)*0x9e3779b97f4a7c15ULL,31);
    }
};

int intersect_count(const W *a,const W *b,int n){
#ifdef __aarch64__
    assert(n<=8000);
    uint16x8_t sum=vdupq_n_u16(0);
    int i=0;
    for (;i+1<n;i+=2){
        uint64x2_t mask=vandq_u64(vld1q_u64(a+i),vld1q_u64(b+i));
        sum=vpadalq_u8(sum,vcntq_u8(vreinterpretq_u8_u64(mask)));
    }
    return vaddlvq_u16(sum)+(i<n?std::popcount(a[i]&b[i]):0);
#else
    int total=0;
    for(int i=0;i<n;++i)total+=std::popcount(a[i]&b[i]);
    return total;
#endif
}

struct Geometry {
    std::vector<W> traces;
    std::array<std::vector<int>,num_points> incident;
    std::array<int,num_points> singleton_name{};
    std::array<bool,num_points> may_singleton{};
    int total=0,missing=0;
    std::vector<M> rows;

    explicit Geometry(const std::vector<W>& blocks):traces(blocks){
        assert(!blocks.empty()&&blocks.size()<=128);
        std::array<W,num_points> covered{};
        for(int i=0;i<int(blocks.size());++i){
            auto block=blocks[i];
            assert(!(block&~full)&&2<=std::popcount(block)&&std::popcount(block)<=4);
            for(W p=block;p;p&=p-1){
                int j=std::countr_zero(p);
                assert(!(covered[j]&block));
                covered[j]|=block^(W{1}<<j);
                incident[j].push_back(i);
            }
        }
        singleton_name.fill(-1);
        total=blocks.size();
        for(int p=0;p<num_points;++p){
            int d=incident[p].size();
            assert(d<=13&&covered[p]==(full^(W{1}<<p)));
            total+=13-d;
            may_singleton[p]=d<13;
            if(d==12&&traces.size()<128){
                singleton_name[p]=traces.size();
                traces.push_back(W{1}<<p);
            }
        }
        missing=130-total;
        assert(missing>=0&&missing<10);
        partition(full,0,0);
        std::sort(rows.begin(),rows.end());
        assert(std::adjacent_find(rows.begin(),rows.end())==rows.end());
    }

    void partition(W left,int used,M named){
        if(!left){
            if(10-missing<=used)rows.push_back(named);
            return;
        }
        if(std::popcount(left)>4*(10-used))return;
        int p=std::countr_zero(left);
        if(may_singleton[p])
            partition(left^(W{1}<<p),used+1,named|(singleton_name[p]<0?M{0}:bit(singleton_name[p])));
        for(int i:incident[p])
            if((left&traces[i])==traces[i])partition(left^traces[i],used+1,named|bit(i));
    }
};

class Anchor {
    using Bits=std::vector<W>;
    const Geometry &g;
    const int root;
    int width=0;
    std::vector<M> choices;
    std::vector<int> global;
    std::vector<int> local;
    std::array<Bits,128> hit;
    std::array<Bits,slots+1> active;
    std::vector<Bits> bad;
    std::unordered_map<int,Bits> cache;
    std::unordered_map<M,int,Hash> lookup;
    CoverRows stack{};
    Bits all;
    bool limit=false;
    std::uint64_t cap=std::numeric_limits<std::uint64_t>::max();

    const Bits& conflict(int outside){
        auto [it,added]=cache.try_emplace(outside);
        if(!added)return it->second;
        auto & result=it->second;
        result.assign(width,0);
        const M what=g.rows[outside];
        for(int w=0;w<width;++w){
            W once=0;
            for(M x=what;x;x&=x-1){
                W more=hit[first(x)][w];
                result[w]|=once&more;
                once|=more;
            }
        }
        const int same=local[outside];
        if(same>=0)result[same/64]&=~(W{1}<<(same%64));
        // Control some real generated lists against the direct intersection rule.
        if(cache.size()<=3)
            for(int i=0;i<int(global.size());++i)
                assert(bool(result[i/64]&(W{1}<<(i%64)))==
                       (global[i]!=outside&&weight(g.rows[global[i]]&what)>=2));
        return result;
    }

    void take(int row,int depth){
        auto &blocked=bad[row];
        if(blocked.empty()){
            blocked.resize(width);
            for(M s=choices[row];s;s&=s-1)
                for(int w=0;w<width;++w)blocked[w]|=hit[first(s)][w];
        }
        for(int w=0;w<width;++w)active[depth+1][w]=active[depth][w]&~blocked[w];
        stack[depth]=global[row];
    }

    template<class Apply> bool search(M left,int depth,Apply &apply){
        if(++nodes>cap){limit=true;return true;}
        if(!left)return depth==slots&&apply(stack);
        if(depth==slots)return false;
        if(depth==slots-1){
            auto i=lookup.find(left);
            if(i==lookup.end())return false;
            int j=i->second;
            if(!(active[depth][j/64]&(W{1}<<(j%64))))return false;
            stack[depth]=global[j];
            return apply(stack);
        }
        int pivot=-1,min=std::numeric_limits<int>::max();
        for(M s=left;s;s&=s-1){
            int i=first(s);
            int count=intersect_count(active[depth].data(),hit[i].data(),width);
            if(!count)return false;
            if(count<min){min=count;pivot=i;if(min==1)break;}
        }
        assert(pivot>=0);
        for(int w=0;w<width;++w)
            for(W next=active[depth][w]&hit[pivot][w];next;next&=next-1){
                int j=w*64+std::countr_zero(next);
                assert((choices[j]&left)==choices[j]);
                take(j,depth);
                if(search(left^choices[j],depth+1,apply))return true;
            }
        return false;
    }

    bool start_against(const CoverRows &a,int root_a,
                       const CoverRows *b,int root_b,M &left,int &depth){
        active[0]=all;
        left=need;
        depth=0;
        std::array<int,2> forced{-1,-1};
        auto filter=[&](const CoverRows& rows,int other,int index){
            for(int r:rows){
                const auto &blocked=conflict(r);
                for(int w=0;w<width;++w)active[0][w]&=~blocked[w];
                if((need&bit(other))&&(g.rows[r]&bit(root))){
                    assert(forced[index]<0&&local[r]>=0);
                    forced[index]=local[r];
                }
            }
            assert(bool(need&bit(other))==(forced[index]>=0));
        };
        filter(a,root_a,0);
        if(b)filter(*b,root_b,1);
        for(int k=0;k<2;++k){
            int i=forced[k];
            if(i<0||(k==1&&i==forced[0]))continue;
            if(!(active[depth][i/64]&(W{1}<<(i%64))))return false;
            assert((choices[i]&left)==choices[i]);
            take(i,depth++);
            left^=choices[i];
        }
        return true;
    }

public:
    M need=0;
    std::uint64_t nodes=0;
    explicit Anchor(const Geometry& geometry,int line):g(geometry),root(line),local(g.rows.size(),-1){
        assert(std::popcount(g.traces[root])==4);
        for(int j=0;j<int(g.traces.size());++j)if(!(g.traces[j]&g.traces[root]))need|=bit(j);
        for(int i=0;i<int(g.rows.size());++i)if(g.rows[i]&bit(root)){
            M reduced=g.rows[i]^bit(root);
            assert(reduced&&(reduced&need)==reduced);
            local[i]=global.size();
            assert(lookup.emplace(reduced,global.size()).second);
            global.push_back(i);
            choices.push_back(reduced);
        }
        width=(choices.size()+63)/64;
        for(auto &v:hit)v.resize(width);
        for(auto &v:active)v.resize(width);
        all.resize(width);bad.resize(choices.size());
        for(int i=0;i<int(global.size());++i){
            W flag=W{1}<<(i%64);
            all[i/64]|=flag;
            for(M m=g.rows[global[i]];m;m&=m-1)hit[first(m)][i/64]|=flag;
        }
    }

    bool enumerate(std::vector<CoverRows>& answer){
        active[0]=all;
        nodes=0;limit=false;
        cap=std::numeric_limits<std::uint64_t>::max();
        auto callback=[&](const CoverRows &s){answer.push_back(s);return false;};
        return !search(need,0,callback)&&!limit;
    }

    // 0 = exhausted without witness; 1 = witness; 2 = continuation unknown.
    int exists(const CoverRows &a,int root_a,const CoverRows *b=nullptr,int root_b=-1,
               std::uint64_t budget=std::numeric_limits<std::uint64_t>::max()){
        nodes=0;limit=false;cap=budget;
        M left;int depth;
        if(!start_against(a,root_a,b,root_b,left,depth))return 0;
        auto witness=[&](auto &){return true;};
        bool answer=search(left,depth,witness);
        if(limit)return 2;
        return answer?1:0;
    }

    bool small_domain(const CoverRows& a,int root_a,std::vector<CoverRows>& out,
                      std::uint64_t limit_nodes=150'000,std::size_t limit_rows=256){
        nodes=0;limit=false;cap=limit_nodes;
        M left;int depth;
        if(!start_against(a,root_a,nullptr,-1,left,depth))return true;
        auto callback=[&](const CoverRows& option){
            out.push_back(option);
            return out.size()>limit_rows;
        };
        return !search(left,depth,callback)&&!limit;
    }
};

struct Input { W mask;std::vector<W> blocks; };

void check(const Input& input,std::uint64_t expected){
    auto started=std::clock();
    Geometry g(input.blocks);
    std::vector<int> anchors;
    std::array<int,128> supports{};
    for(M row:g.rows)for(M b=row;b;b&=b-1)++supports[first(b)];
    for(int i=0;i<int(g.traces.size());++i)
        if(std::popcount(g.traces[i])==4)anchors.push_back(i);
    assert(anchors.size()>=3);
    std::sort(anchors.begin(),anchors.end(),[&](int a,int b){
        return supports[a]==supports[b]?a<b:supports[a]<supports[b];
    });
    const int start=anchors[0];
    std::vector<std::unique_ptr<Anchor>> data(g.traces.size());
    auto get=[&](int a)->Anchor&{
        if(!data[a])data[a]=std::make_unique<Anchor>(g,a);
        return *data[a];
    };
    std::vector<CoverRows> live;
    auto &primary=get(start);
    assert(primary.enumerate(live)&&live.size()==expected);
    std::cout<<"mask "<<input.mask<<" named "<<g.traces.size()<<" meeting "<<g.total
             <<" menu "<<g.rows.size()<<" first "<<start<<" covers "<<live.size()
             <<" first_nodes "<<primary.nodes<<std::endl;

    std::vector<int> order(anchors.begin()+1,anchors.end());
    if(live.size()>500){
        std::vector<double> rate(g.traces.size());
        std::size_t samples=32;
        for(int a:order){
            auto &second=get(a);
            std::uint64_t cost=0;
            int killed=0;
            for(std::size_t j=0;j<samples;++j){
                auto &r=live[(2*j+1)*live.size()/(2*samples)];
                killed+=second.exists(r,start,nullptr,-1,2000)==0;
                cost+=second.nodes;
            }
            rate[a]=double(killed)/(cost+64*samples);
        }
        std::stable_sort(order.begin(),order.end(),[&](int a,int b){return rate[a]>rate[b];});
    }
    for(int a:order){
        if(live.empty())break;
        auto &second=get(a);
        std::size_t out=0;
        std::uint64_t work=0;
        for(const auto &r:live){
            auto result=second.exists(r,start);
            assert(result!=2);
            if(result)live[out++]=r;
            work+=second.nodes;
        }
        std::cout<<"  anchor "<<a<<" "<<live.size()<<"->"<<out<<" nodes "<<work<<std::endl;
        live.resize(out);
    }
    std::size_t unresolved=0,classified=0;
    for(auto &r:live){
        int first_other=-1;
        std::vector<CoverRows> domain;
        for(int a:order){
            std::vector<CoverRows> partial;
            if(!get(a).small_domain(r,start,partial))continue;
            assert(!partial.empty());
            if(first_other<0||partial.size()<domain.size()){
                first_other=a;
                domain.swap(partial);
            }
            if(domain.size()==1)break;
        }
        if(first_other<0){
            ++unresolved;
            std::cout<<"  residual "<<classified++<<" no completed secondary domain"<<std::endl;
            continue;
        }
        auto initial=domain.size();
        std::uint64_t limits=0;
        for(int c:order){
            if(domain.empty())break;
            if(c==first_other)continue;
            auto &third=get(c);
            std::size_t keep=0;
            for(auto &s:domain){
                int outcome=third.exists(r,start,&s,first_other,500000);
                limits+=outcome==2;
                if(outcome)domain[keep++]=s;
            }
            domain.resize(keep);
        }
        unresolved+=!domain.empty();
        std::cout<<"  residual "<<classified++<<" second "<<first_other<<" choices "<<initial
                 <<" survivors "<<domain.size()<<" third_limits "<<limits<<std::endl;
    }
    std::cout<<"result "<<input.mask<<" primary "<<expected<<" pairwise "<<live.size()
             <<" remaining "<<unresolved<<" verdict "<<(unresolved?"open":"excluded")
             <<" cpu "<<double(std::clock()-started)/CLOCKS_PER_SEC<<std::endl;
}

int main(){
    int count;
    std::cin>>count;
    assert(std::cin&&count==500);
    std::vector<std::pair<Input,std::uint64_t>> cases;
    std::set<W> seen;
    for(int i=0;i<count;++i){
        Input input{};
        int n,b;
        std::uint64_t expected;
        std::cin>>input.mask>>n>>b>>expected;
        assert(std::cin&&n==26&&0<b&&b<=128&&seen.insert(input.mask).second);
        input.blocks.resize(b);
        for(auto &trace:input.blocks)std::cin>>trace;
        assert(std::cin);
        cases.emplace_back(std::move(input),expected);
    }
    std::cin>>std::ws;assert(std::cin.eof());
    for(std::size_t i=0;i<priority.size();++i)assert(cases[i].first.mask==priority[i]);
    for(auto &[design,count_first]:cases)check(design,count_first);
    std::cout<<"CHECKED "<<cases.size()<<std::endl;
}
