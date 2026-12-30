#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <string>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#ifdef NDEBUG
#error Assertions required
#endif

using U = std::uint64_t;
using M = __uint128_t;
using Point = std::array<int,4>;
using Resolution = std::array<int,9>;
constexpr U Deleted=554126303519;
constexpr U Visible=((U{1}<<40)-1)^Deleted;
constexpr int Lines=127;
constexpr std::array<int,5> Secondary{40,42,43,44,5};

M name(int i) { assert(0<=i&&i<128); return M{1}<<i; }
U point(int i) { assert(0<=i&&i<40); return U{1}<<i; }
int lowest(M m){
    assert(m);
    return static_cast<U>(m)?std::countr_zero(static_cast<U>(m)):
        64+std::countr_zero(static_cast<U>(m>>64));
}
int size(M m){return std::popcount(static_cast<U>(m))+std::popcount(static_cast<U>(m>>64));}

struct MaskHash {
    std::size_t operator()(M m) const {
        U a=static_cast<U>(m),b=static_cast<U>(m>>64);
        return a^std::rotl(b*0x9e3779b97f4a7c15ULL,23);
    }
};
struct ResolutionHash {
    std::size_t operator()(const Resolution &r) const {
        U h=0x9e3779b97f4a7c15ULL;
        for(int v:r)h=std::rotl(h,7)^(U(v)*0x517cc1b727220a95ULL);
        return h;
    }
};

struct Geometry {
    std::vector<U> full;
    std::array<U,Lines> line{},trace{};
    std::array<std::vector<int>,40> through;
    std::vector<M> menu;
    std::vector<std::array<int,Lines>> group;

    explicit Geometry(bool use_group) {
        assert(std::popcount(Visible)==28&&std::popcount(Deleted)==12);
        std::vector<Point> points;
        for(int a=0;a<3;++a)for(int b=0;b<3;++b)
            for(int c=0;c<3;++c)for(int d=0;d<3;++d) {
                Point v{a,b,c,d};
                auto k=std::find_if(v.begin(),v.end(),[](int n){return n!=0;});
                if(k!=v.end()&&*k==1)points.push_back(v);
            }
        assert(points.size()==40);
        auto index=[&](Point v){
            auto k=std::find_if(v.begin(),v.end(),[](int n){return n!=0;});
            assert(k!=v.end());
            if(*k==2)for(auto &n:v)n=2*n%3;
            auto a=std::lower_bound(points.begin(),points.end(),v);
            assert(a!=points.end()&&*a==v);
            return int(a-points.begin());
        };
        std::set<U> discovered;
        for(int i=0;i<40;++i)for(int j=i+1;j<40;++j){
            Point a{},b{};
            for(int k=0;k<4;++k){
                a[k]=(points[i][k]+points[j][k])%3;
                b[k]=(points[i][k]+3-points[j][k])%3;
            }
            U l=point(i)|point(j)|point(index(a))|point(index(b));
            assert(std::popcount(l)==4);
            discovered.insert(l);
        }
        assert(discovered.size()==130);
        full.assign(discovered.begin(),discovered.end());
        line[0]=full[72];
        int n=1;
        std::vector<int> empty;
        for(int i=0;i<130;++i){
            if(i==72)continue;
            if(full[i]&Visible)line[n++]=full[i];
            else empty.push_back(i);
        }
        assert((empty==std::vector<int>{0,47,121}));
        assert(n==Lines&&std::popcount(line[0]&Visible)==4);
        std::set<U> used;
        U singles=0;
        int count_single=0;
        for(int i=0;i<Lines;++i){
            trace[i]=line[i]&Visible;
            assert(trace[i]&&used.insert(trace[i]).second);
            if(std::popcount(trace[i])==1){singles|=trace[i];++count_single;}
            for(auto p=trace[i];p;p&=p-1)through[std::countr_zero(p)].push_back(i);
        }
        assert(count_single==4&&singles==trace[0]);
        for(U p=Visible;p;p&=p-1)
            assert(through[std::countr_zero(p)].size()==13);
        std::cout<<"127 named traces, four unique singletons; anchors";
        for(int a:Secondary){
            int source=std::lower_bound(full.begin(),full.end(),line[a])-full.begin();
            assert(source==a);
            std::cout<<" "<<a<<":"<<std::popcount(trace[a]);
        }
        std::cout<<"\n"<<std::flush;
        partitions(Visible,13,0);
        std::sort(menu.begin(),menu.end());
        assert(menu.size()==65040&&std::adjacent_find(menu.begin(),menu.end())==menu.end());
        std::set<M> original;
        for(U x=Deleted;x;x&=x-1) {
            M row=0;
            for(int i=0;i<Lines;++i)if(line[i]&(x&-x))row|=name(i);
            assert(std::binary_search(menu.begin(),menu.end(),row));
            assert(original.insert(row).second);
        }
        assert(original.size()==12);
        int restoration=0;
        for(M row:menu)for(U x=Deleted;x;x&=x-1){
            int can=0,empties=0;
            for(M b=row;b;b&=b-1)can+=bool(line[lowest(b)]&(x&-x));
            for(int i:empty)empties+=bool(full[i]&(x&-x));
            can+=std::min(13-size(row),empties);
            if(can>=12){assert(original.contains(row));++restoration;break;}
        }
        assert(restoration==12);
        std::cout<<menu.size()<<" exterior rows including "<<original.size()
                 <<" restorable originals\n"<<std::flush;
        if(use_group)read_motions();
    }

    void partitions(U rest,int slots,M row) {
        if(!rest){menu.push_back(row);return;}
        if(std::popcount(rest)>4*slots)return;
        int pivot=std::countr_zero(rest);
        for(int i:through[pivot])if((rest&trace[i])==trace[i])
            partitions(rest^trace[i],slots-1,row|name(i));
    }

    void read_motions() {
        std::map<U,int> id;
        for(int i=0;i<Lines;++i)id.emplace(line[i],i);
        std::ifstream input("motions.txt");
        assert(input);
        std::set<std::array<int,40>> points;
        for(int g=0;g<144;++g){
            std::array<int,40> p{};
            U used=0,missing=0;
            for(int i=0;i<40;++i){
                input>>p[i];assert(input&&!(used&point(p[i])));
                used|=point(p[i]);
                if(Deleted&point(i))missing|=point(p[i]);
            }
            assert(missing==Deleted&&points.insert(p).second);
            auto move=[&](U mask){
                U image=0;
                for(;mask;mask&=mask-1)image|=point(p[std::countr_zero(mask)]);
                return image;
            };
            for(U l:full)assert(std::binary_search(full.begin(),full.end(),move(l)));
            std::array<int,Lines> m{};
            for(int i=0;i<Lines;++i)m[i]=id.at(move(line[i]));
            assert(m[0]==0);
            group.push_back(m);
        }
        input>>std::ws;assert(input.eof());
        for(auto &g:points)for(auto &h:points){
            std::array<int,40> compose{};
            for(int i=0;i<40;++i)compose[i]=g[h[i]];
            assert(points.contains(compose));
        }
        std::cout<<"144 motions verified, with closure and fixed source line 72\n"<<std::flush;
    }
};

class Cover {
    using Bits=std::vector<U>;
    const Geometry &g;
    int anchor;
    std::vector<M> rows;
    std::array<Bits,Lines> hit;
    std::array<Bits,14> active;
    std::vector<Bits> bad;
    std::array<int,13> stack{};
    std::size_t width;
    int slots;
public:
    M demand=0;
    std::vector<int> ids;
    std::vector<int> by_global;
    std::uint64_t nodes=0;

    Cover(const Geometry &geo,int a):g(geo),anchor(a),by_global(g.menu.size(),-1){
        slots=13-std::popcount(g.trace[a]);
        for(int i=0;i<Lines;++i)if(!(g.trace[i]&g.trace[a]))demand|=name(i);
        for(int i=0;i<int(g.menu.size());++i)if(g.menu[i]&name(a)){
            by_global[i]=ids.size();ids.push_back(i);
            M reduced=g.menu[i]^name(a);
            assert(reduced&&(reduced&demand)==reduced);
            rows.push_back(reduced);
        }
        width=(ids.size()+63)/64;
        for(auto &bits:hit)bits.resize(width);
        for(auto &bits:active)bits.resize(width);
        bad.resize(ids.size());
        for(int r=0;r<int(ids.size());++r){
            active[0][r/64]|=U{1}<<(r%64);
            for(M m=g.menu[ids[r]];m;m&=m-1)hit[lowest(m)][r/64]|=U{1}<<(r%64);
        }
    }

    const Bits &conflicts(int row){
        auto &out=bad[row];
        if(out.empty()){
            out.resize(width);
            for(M r=rows[row];r;r&=r-1){
                const auto &blocked=hit[lowest(r)];
                for(std::size_t w=0;w<width;++w)out[w]|=blocked[w];
            }
        }
        return out;
    }

    void take(int row,int depth){
        const auto &blocked=conflicts(row);
        for(std::size_t w=0;w<width;++w)
            active[depth+1][w]=active[depth][w]&~blocked[w];
        stack[depth]=ids[row];
    }

    template<class Yield>
    bool visit(M left,int depth,Yield &yield){
        ++nodes;
        if(!left)return depth==slots&&yield(stack,slots);
        if(depth==slots)return false;
        int pivot=-1,minimum=std::numeric_limits<int>::max();
        for(M m=left;m;m&=m-1){
            int b=lowest(m),count=0;
            for(std::size_t w=0;w<width;++w)
                count+=std::popcount(active[depth][w]&hit[b][w]);
            if(!count)return false;
            if(count<minimum){minimum=count;pivot=b;if(minimum==1)break;}
        }
        assert(pivot>=0);
        for(std::size_t w=0;w<width;++w)
            for(U b=active[depth][w]&hit[pivot][w];b;b&=b-1){
                int row=64*w+std::countr_zero(b);
                assert((rows[row]&left)==rows[row]);
                take(row,depth);
                if(visit(left^rows[row],depth+1,yield))return true;
            }
        return false;
    }

    std::vector<U> forbid(int global) const {
        auto ref=g.menu[global];
        std::vector<U> mask(width);
        for(std::size_t w=0;w<width;++w){
            U seen=0;
            for(M m=ref;m;m&=m-1){
                U cross=hit[lowest(m)][w];
                mask[w]|=cross&seen;
                seen|=cross;
            }
        }
        int same=by_global[global];
        if(same>=0)mask[same/64]&=~(U{1}<<(same%64));
        for(int j=0;j<int(ids.size());++j)
            assert(bool(mask[j/64]&(U{1}<<(j%64)))==
                   (ids[j]!=global&&size(ref&g.menu[ids[j]])>=2));
        return mask;
    }

    bool compatible(const Resolution &selected,std::vector<std::vector<U>> &cache){
        std::fill(active[0].begin(),active[0].end(),0);
        for(int i=0;i<int(ids.size());++i)active[0][i/64]|=U{1}<<(i%64);
        int forced=-1;
        for(int row:selected){
            auto &mask=cache[row];
            if(mask.empty())mask=forbid(row);
            for(std::size_t w=0;w<width;++w)active[0][w]&=~mask[w];
            if((demand&name(0))&&(g.menu[row]&name(anchor))){
                assert(forced<0&&by_global[row]>=0);
                forced=by_global[row];
            }
        }
        auto valid=[&](const auto &chosen,int n){
            M used=0;
            for(int j=0;j<n;++j){
                M mask=g.menu[chosen[j]]^name(anchor);
                assert(!(used&mask));used|=mask;
                for(int prior:selected)
                    assert(prior==chosen[j]||size(g.menu[prior]&g.menu[chosen[j]])<=1);
            }
            assert(used==demand);
            return true;
        };
        if(demand&name(0)){
            assert(forced>=0);
            if(!(active[0][forced/64]&(U{1}<<(forced%64))))return false;
            take(forced,0);
            return visit(demand^rows[forced],1,valid);
        }
        return visit(demand,0,valid);
    }
};

int main(int argc,char **argv){
    bool raw_mode=argc==2&&std::string(argv[1])=="--raw";
    assert(argc==1||raw_mode);
    Geometry g(!raw_mode);
    Cover first(g,0);
    std::unordered_map<M,int,MaskHash> indices;
    for(int i:first.ids)assert(indices.emplace(g.menu[i],i).second);
    std::vector<std::map<int,int>> mapping(g.group.size());
    for(std::size_t k=0;k<g.group.size();++k)
        for(int i:first.ids){
            M transformed=0;
            for(M r=g.menu[i];r;r&=r-1)transformed|=name(g.group[k][lowest(r)]);
            mapping[k][i]=indices.at(transformed);
        }
    std::unordered_set<Resolution,ResolutionHash> seen;
    if(!raw_mode)seen.reserve(2'000'000);
    std::vector<Resolution> reps;
    std::uint64_t raw=0;
    std::ofstream first_checkpoint;
    if(!raw_mode)first_checkpoint.open("build/first-representatives.txt");
    auto collect=[&](const auto &chosen,int slots){
        assert(slots==9);
        ++raw;
        Resolution resolution{};
        std::copy_n(chosen.begin(),9,resolution.begin());
        std::sort(resolution.begin(),resolution.end());
        if(raw_mode){reps.push_back(resolution);return false;}
        if(seen.contains(resolution))return false;
        reps.push_back(resolution);
        unsigned covered=0;
        for(auto &mo:mapping){
            Resolution image{};
            for(int j=0;j<9;++j)image[j]=mo.at(resolution[j]);
            std::sort(image.begin(),image.end());
            covered+=seen.insert(image).second;
        }
        assert(seen.contains(resolution)&&covered>0);
        first_checkpoint<<covered;
        for(int r:resolution)first_checkpoint<<" "<<r;
        first_checkpoint<<"\n";
        if(reps.size()%5000==0)first_checkpoint.flush();
        return false;
    };
    assert(!first.visit(first.demand,0,collect));
    assert(raw_mode ? reps.size()==raw : seen.size()==raw);
    std::cout<<"R first resolutions "<<raw<<" reps "<<reps.size()<<" nodes "<<first.nodes<<"\n"<<std::flush;
    if(!raw_mode)first_checkpoint.close();
    seen.clear();seen.rehash(0);

    for(int a:Secondary){
        Cover other(g,a);
        std::vector<std::vector<U>> cached(g.menu.size());
        std::vector<Resolution> survivors;
        std::ofstream checkpoint;
        if(!raw_mode)checkpoint.open("build/later-"+std::to_string(a)+".txt");
        std::uint64_t checked=0;
        for(auto &r:reps){
            bool possible=other.compatible(r,cached);
            if(!raw_mode)checkpoint<<checked<<" "<<possible<<" "<<other.nodes<<"\n";
            ++checked;
            if(possible)survivors.push_back(r);
            if(!raw_mode&&checked%1000==0)checkpoint.flush();
        }
        std::cout<<"source anchor "<<a<<" checked "<<reps.size()
                 <<" surviving "<<survivors.size()<<" nodes "<<other.nodes<<"\n"<<std::flush;
        reps.swap(survivors);
        if(reps.empty())break;
    }
    std::cout<<"Final surviving representatives "<<reps.size()<<"\n"<<std::flush;
    return reps.empty()?0:2;
}
