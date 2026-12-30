#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#ifdef NDEBUG
#error Assertions required
#endif

using std::uint32_t;
using std::uint64_t;
using Signature = std::bitset<130>;
using Position = std::array<int,4>;
using Motion = std::array<int,130>;
constexpr uint32_t ALL = (uint32_t{1} << 26) - 1;
constexpr uint64_t ALL40 = (uint64_t{1} << 40) - 1;

uint64_t at(int i) {
    assert(0 <= i && i < 40);
    return uint64_t{1} << i;
}

std::vector<Position> projective_points() {
    std::vector<Position> points;
    for (int a=0;a<3;++a) for (int b=0;b<3;++b)
        for (int c=0;c<3;++c) for (int d=0;d<3;++d) {
            Position v{a,b,c,d};
            auto leading=std::find_if(v.begin(),v.end(),[](int x){return x!=0;});
            if (leading!=v.end() && *leading==1) points.push_back(v);
        }
    assert(points.size()==40);
    return points;
}

std::vector<uint64_t> projective_lines(const std::vector<Position> &points) {
    auto index=[&](Position v) {
        auto leading=std::find_if(v.begin(),v.end(),[](int x){return x!=0;});
        assert(leading!=v.end());
        if (*leading==2)
            for (int &entry:v) entry=2*entry%3;
        auto place=std::lower_bound(points.begin(),points.end(),v);
        assert(place!=points.end() && *place==v);
        return int(place-points.begin());
    };
    std::set<uint64_t> seen;
    for (int a=0;a<40;++a) for (int b=a+1;b<40;++b) {
        Position add{}, diff{};
        for (int j=0;j<4;++j) {
            add[j]=(points[a][j]+points[b][j])%3;
            diff[j]=(points[a][j]+3-points[b][j])%3;
        }
        auto line=at(a)|at(b)|at(index(add))|at(index(diff));
        assert(std::popcount(line)==4);
        seen.insert(line);
    }
    assert(seen.size()==130);
    return {seen.begin(),seen.end()};
}

std::map<uint64_t,std::vector<Motion>> checked_motions(const std::vector<uint64_t> &lines) {
    std::ifstream source("stabilizers.txt");
    assert(source);
    std::map<uint64_t,std::vector<Motion>> groups;
    uint64_t x;
    int n;
    while (source>>x>>n) {
        assert(n>0 && n<=144 && std::popcount(x)==14 && !groups.contains(x));
        auto &group=groups[x];
        std::set<std::array<int,40>> distinct;
        for (int j=0;j<n;++j) {
            std::array<int,40> p{};
            uint64_t used=0, deleted=0;
            for (int i=0;i<40;++i) {
                source>>p[i];
                assert(source && !(used&at(p[i])));
                used|=at(p[i]);
                if (x&at(i)) deleted|=at(p[i]);
            }
            assert(used==ALL40 && deleted==x && distinct.insert(p).second);
            Motion motion{};
            for (int i=0;i<130;++i) {
                uint64_t moved=0;
                for (auto s=lines[i];s;s&=s-1) moved|=at(p[std::countr_zero(s)]);
                auto found=std::lower_bound(lines.begin(),lines.end(),moved);
                assert(found!=lines.end() && *found==moved);
                motion[i]=int(found-lines.begin());
            }
            group.push_back(motion);
        }
    }
    assert(source.eof() && groups.size()==13);
    return groups;
}

struct Stats {
    uint64_t mask;
    int group,outer,inner,reps,rule,selected,low,high;
};

std::vector<Stats> checked_stats(const std::filesystem::path &path) {
    std::ifstream input(path);
    assert(input);
    std::vector<Stats> stats;
    std::set<uint64_t> seen;
    for (std::string line;std::getline(input,line);) {
        Stats s{};
        std::string group,outer,inner,reps,rule,selected,low,high;
        std::istringstream row(line);
        row>>s.mask>>group>>s.group>>outer>>s.outer>>inner>>s.inner>>reps>>s.reps
           >>rule>>s.rule>>selected>>s.selected>>low>>s.low>>high>>s.high;
        assert(row && group=="group" && outer=="outer" && inner=="inner" && reps=="reps" &&
               rule=="rule" && selected=="selected" && low=="avg_low" && high=="avg_high");
        row>>std::ws;
        assert(row.eof() && seen.insert(s.mask).second);
        stats.push_back(s);
    }
    assert(stats.size()==13);
    return stats;
}

struct Design {
    std::array<uint32_t,130> traces{};
    std::array<std::vector<uint32_t>,26> options;
    std::array<bool,26> singleton{};
    int singleton_lines=0;
    const std::vector<uint64_t>& full;

    Design(uint64_t deleted,const std::vector<Position>& points,const std::vector<uint64_t>& lines)
        : full(lines) {
        assert((deleted&~ALL40)==0 && std::popcount(deleted)==14);
        auto visible=ALL40^deleted;
        bool plane_visible=false;
        for (auto v:points) {
            uint64_t form=0;
            for (int i=0;i<40;++i) {
                int dot=0;
                for (int j=0;j<4;++j) dot+=v[j]*points[i][j];
                if (dot%3==0) form|=at(i);
            }
            assert(std::popcount(form)==13);
            plane_visible|=(form&deleted)==0;
        }
        assert(plane_visible);
        std::array<int,26> singleton_degree{};
        for (int i=0;i<130;++i) {
            int p=0;
            for (auto left=visible;left;left&=left-1,++p)
                if ((left&-left)&lines[i]) traces[i]|=uint32_t{1}<<p;
            auto mask=traces[i];
            assert(mask && std::popcount(mask)<=4);
            if (std::popcount(mask)==1) {
                ++singleton_degree[std::countr_zero(mask)];
                ++singleton_lines;
            } else {
                for (auto left=mask;left;left&=left-1)
                    options[std::countr_zero(left)].push_back(mask);
            }
        }
        for (int i=0;i<26;++i) {
            assert(options[i].size()+singleton_degree[i]==13);
            singleton[i]=singleton_degree[i]>0;
        }
    }

    bool valid(const std::vector<int>& blocks,int parts,int largest) const {
        if (blocks.size()>static_cast<std::size_t>(parts)) return false;
        uint32_t taken=0;
        for (int j:blocks) {
            if (j<0 || j>=130) return false;
            auto trace=traces[j];
            auto size=std::popcount(trace);
            if (size<2 || size>largest || (taken&trace)) return false;
            taken|=trace;
        }
        auto left=ALL^taken;
        if (int(blocks.size())+std::popcount(left)!=parts) return false;
        for (;left;left&=left-1)
            if (!singleton[std::countr_zero(left)]) return false;
        return true;
    }

    bool qualifies(const std::vector<int>& blocks,int rule) const {
        if (rule>=0) return std::find(blocks.begin(),blocks.end(),rule)!=blocks.end();
        auto used_single=(13-int(blocks.size()))*14;
        assert(rule==-1 || rule==-2);
        return rule==-1 ? used_single<=3*singleton_lines : used_single>=3*singleton_lines;
    }
};

struct CountPartitions {
    const Design &d;
    int max_size;
    std::unordered_map<uint64_t,uint64_t> memo;
    uint64_t count(uint32_t left,int slots,int singles) {
        if (!left) return slots==0;
        const int size=std::popcount(left);
        if (slots<1 || singles<0 || size<slots || size>slots*max_size) return 0;
        singles=std::min(singles,slots);
        auto key=uint64_t(left)|(uint64_t(slots)<<26)|(uint64_t(singles)<<30);
        if (auto it=memo.find(key);it!=memo.end()) return it->second;
        int pivot=std::countr_zero(left);
        uint64_t total=0;
        auto accumulate=[&](uint64_t value){assert(total+value>=total);total+=value;};
        if (d.singleton[pivot] && singles)
            accumulate(count(left^(uint32_t{1}<<pivot),slots-1,singles-1));
        for (auto part:d.options[pivot])
            if ((part&left)==part && std::popcount(part)<=max_size)
                accumulate(count(left^part,slots-1,singles));
        memo.emplace(key,total);
        return total;
    }
};

Signature signature(const std::vector<int>& blocks) {
    Signature result;
    for (int j:blocks) {
        assert(!result.test(j));
        result.set(j);
    }
    return result;
}

void check(const Stats &s,const std::vector<Position>& points,
           const std::vector<uint64_t>& lines,const std::vector<Motion>& group,
           const std::filesystem::path& input_dir,bool control) {
    assert(int(group.size())==s.group);
    Design d(s.mask,points,lines);
    if (s.rule>=0) assert(s.rule<130 && std::popcount(d.traces[s.rule])==3);
    else assert(s.rule==-1 || s.rule==-2);
    std::unordered_set<Signature> originals;
    std::unordered_set<Signature> covered;
    for (auto deleted=s.mask;deleted;deleted&=deleted-1) {
        uint64_t x=deleted&-deleted;
        std::vector<int> block;
        for (int j=0;j<130;++j)
            if ((lines[j]&x) && std::popcount(d.traces[j])>=2) block.push_back(j);
        assert(d.valid(block,13,3));
        auto sig=signature(block);
        assert(originals.insert(sig).second);
        if (d.qualifies(block,s.rule)) assert(covered.insert(sig).second);
    }
    assert(originals.size()==14);
    const auto original_count=covered.size();
    std::ifstream input(input_dir/(std::to_string(s.mask)+".in"));
    assert(input);
    for (auto t:d.traces) {
        uint32_t observed;
        input>>observed;
        assert(input && observed==t);
    }
    std::unordered_set<Signature> outer,inner;
    int parts,n;
    std::unordered_set<Signature> first_images;
    bool spurious_rejected=false;
    while (input>>parts>>n) {
        assert((parts==10 || parts==13) && n>0 && n<=parts);
        std::vector<int> blocks(n);
        for (auto &x:blocks) input>>x;
        assert(input && d.valid(blocks,parts,parts==10?4:3));
        auto sig=signature(blocks);
        if (parts==10) {
            assert(outer.insert(sig).second);
            if (control && !spurious_rejected) {
                auto bad=blocks;
                assert(bad.size()>=2);
                bad[1]=bad[0];
                assert(!d.valid(bad,parts,4));
                spurious_rejected=true;
            }
            continue;
        }
        assert(inner.insert(sig).second && !originals.contains(sig));
        std::unordered_set<Signature> images;
        for (auto &g:group) {
            std::vector<int> moved;
            for (int j:blocks) moved.push_back(g[j]);
            if (!d.qualifies(moved,s.rule)) continue;
            assert(d.valid(moved,13,3));
            auto image=signature(moved);
            assert(!originals.contains(image));
            images.insert(image);
        }
        assert(!images.empty());
        if (control && first_images.empty()) first_images=images;
        for (auto &image:images) assert(covered.insert(image).second);
    }
    assert(input.eof() && int(outer.size())==s.outer && int(inner.size())==s.selected);
    CountPartitions count_outer{d,4,{}},count_inner{d,3,{}};
    auto outer_total=count_outer.count(ALL,10,10);
    uint64_t inner_total;
    if (s.rule>=0) {
        inner_total=count_inner.count(ALL^d.traces[s.rule],12,12);
    } else if (s.rule==-1) {
        inner_total=count_inner.count(ALL,13,3*d.singleton_lines/14);
    } else {
        int lower=(3*d.singleton_lines+13)/14;
        auto all=count_inner.count(ALL,13,13);
        auto below=count_inner.count(ALL,13,lower-1);
        assert(all>=below);
        inner_total=all-below;
    }
    assert(outer.size()==outer_total && covered.size()==inner_total);
    if (control) {
        assert(spurious_rejected && !first_images.empty());
        auto missing_outer=outer.extract(outer.begin());
        assert(outer.size()!=outer_total);
        assert(outer.insert(std::move(missing_outer)).inserted && outer.size()==outer_total);
        for (auto &image:first_images) assert(covered.erase(image)==1);
        assert(covered.size()!=inner_total);
        for (auto &image:first_images) assert(covered.insert(image).second);
        assert(covered.size()==inner_total);
    }
    std::cout<<s.mask<<" rule "<<s.rule<<" outer "<<outer_total<<" selected "<<inner.size()
             <<" qualifying "<<inner_total<<" originals "<<original_count
             <<" DP states "<<count_outer.memo.size()<<" "<<count_inner.memo.size()<<" PASS\n"<<std::flush;
}

int main(int argc,char** argv) {
    assert(argc==3);
    auto points=projective_points();
    auto lines=projective_lines(points);
    auto groups=checked_motions(lines);
    auto stats=checked_stats(argv[2]);
    for (std::size_t i=0;i<stats.size();++i)
        check(stats[i],points,lines,groups.at(stats[i].mask),argv[1],i==0);
    std::cout<<"All 13 masks covered; omitted outer row, omitted inner representative, "
             <<"and spurious input controls rejected.\n";
}
