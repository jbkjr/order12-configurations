// Check endpoint assignments without a component decomposition. For the five
// extra tables, replay the obstruction with the independent resolution engine.
#define TWO30_LIBRARY
#include "../s72-two30/verifier.cpp"
#include <fstream>
#include <map>
#include <numeric>

using U = std::uint64_t;
using Table = std::vector<U>;
using Tables = std::set<Table>;

Table make_lines() {
    Geometry g = projective_space(3);
    auto pts = g.points;
    std::sort(pts.begin(), pts.end(), [](int a, int b) {return coordinates(a) < coordinates(b);});
    Table out;
    for (Mask l : g.lines) {
        U m = 0;
        while(l) {
            int u = g.points[take(l)];
            m |= U(1) << (std::find(pts.begin(), pts.end(), u) - pts.begin());
        }
        out.push_back(m);
    }
    std::sort(out.begin(), out.end());
    assert(out.size()==130);
    return out;
}

Table compress(Table t, U support) {
    Table ans;
    for (U l : t) {
        U a = 0;
        int i = 0;
        for (U s = support; s; s &= s-1, ++i)
            if (l & (s & -s)) a |= U(1)<<i;
        if (a) ans.push_back(a);
    }
    std::sort(ans.begin(),ans.end());
    assert(ans.size()==127);
    return ans;
}

Tables orient(U deleted, int x, int y, U support) {
    U p = U(1)<<x, q = U(1)<<y, pair = p|q;
    assert(std::popcount(deleted)==11 && std::popcount(support)==30);
    assert((deleted & support)==pair);
    Table stable, variable;
    for (U l : make_lines()) {
        if (std::popcount(l & pair)==1) variable.push_back(l);
        else stable.push_back(l);
    }
    assert(variable.size()==24);
    // Choose the first line through x as fixed. Any two intersecting
    // traces outside the deletion must receive different endpoints.
    int fixed = 0;
    while (!(variable.at(fixed)&p)) ++fixed;
    std::array<unsigned,24> conflict{};
    for (int i=0; i<24; ++i) for (int j=0; j<i; ++j)
        if (variable[i]&variable[j]&~deleted) conflict[i] |= 1u<<j;
    int checked=0, accepted=0;
    Tables output;
    for (unsigned a=0; a<(1u<<24); ++a) {
        if (!(a>>fixed&1) || std::popcount(a)!=12) continue;
        ++checked;
        bool pass=true;
        for(int i=0; i<24; ++i) if (conflict[i] & ((a>>i&1) ? a : ~a)) {
            pass=false; break;
        }
        if (!pass) continue;
        ++accepted;
        auto lines=stable;
        for(int i=0; i<24; ++i)
            lines.push_back((variable[i]&~pair) | ((a>>i&1) ? p : q));
        output.insert(compress(lines, support));
    }
    assert(checked==1352078 && output.size()==8);
    std::cout<<"deleted "<<deleted<<" assignments "<<checked<<" valid "<<accepted
             <<" distinct "<<output.size()<<std::endl;
    return output;
}

void reject(int id, const Table& t) {
    Geometry g;
    g.points.resize(40);
    for(U x : t) g.lines.push_back(x);
    Design d=restrict(g,bit(40)-bit(30),12);
    std::cout<<"table "<<id<<std::endl;
    std::map<int,Pencil> tested;
    for(int i=0;i<127;++i) if(weight(d.blocks[i])==4)
        for(int j=i+1;j<127;++j) if(weight(d.blocks[j])==4 && (d.blocks[i]&d.blocks[j])) {
            for(int k : {i,j}) if(!tested.count(k)) {
                tested.emplace(k,enumerate(d,k,12));
                if(tested.at(k).resolutions.empty()) {
                    std::cout<<"empty root "<<k<<std::endl;
                    return;
                }
            }
            auto pairs=edges(tested.at(i),tested.at(j),false);
            if(std::all_of(pairs.begin(),pairs.end(),[](const auto& r){return r.empty();})) {
                std::cout<<"empty pair "<<i<<" "<<j<<std::endl;
                return;
            }
        }
    assert(false);
}

int main(int argc, char** argv) {
    assert(argc==2);
    std::ifstream in(argv[1]);
    std::array<Table,42> decks;
    for(int i=0;i<42;++i) {
        int id; in>>id; assert(in && id==i);
        decks[i].resize(127);
        for (U& t : decks[i]) {in>>t;assert(in && t && t<(U(1)<<30));}
    }
    int more; assert(!(in>>more) && in.eof());
    // Supports checked in verify/s72-eleven-alt/replay.txt.
    std::array<Tables,4> exact{
        orient(59223,1,8,1099511568778),
        orient(8598333271,1,8,1090913294730),
        orient(4311753151,7,8,1095199874944),
        orient(144847131,23,27,1099509386976)
    };
    for(int d=0;d<4;++d) {
        auto start=decks.begin()+10+8*d;
        assert(Tables(start,start+8)==exact[d]);
    }
    for(int k:{19,21,35,37,38}) reject(k,decks[k]);
    std::cout<<"PASS"<<std::endl;
}
