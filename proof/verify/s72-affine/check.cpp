// If four 3-layer parallel classes are present, every remaining
// class through an internal line uses one line in each layer.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
#include <map>
#include <set>
#ifdef NDEBUG
#error assertions required
#endif
using namespace std;
using M=__uint128_t;
using U=uint32_t;
M bit(int i){assert(i>=0&&i<128);return M(1)<<i;}
int first(M m){assert(m);return uint64_t(m)?countr_zero(uint64_t(m)):64+countr_zero(uint64_t(m>>64));}


using Row=array<int,4>;
using Pattern=array<Row,3>; // class label indexed by layer and direction
using Trip=array<int,3>;
constexpr Row fixedOrder{0,1,2,3};
constexpr Trip layers{0,1,2};

int sum(int x,int y){return (x%3+y%3)%3+3*((x/3+y/3)%3);}
int neg(int x){return sum(x,x);}
int form(int d,int x){
 int a=x%3,b=x/3;
 return d==0?a:d==1?b:(a+(d-1)*b)%3;
}
int direction(int j){
    // The first two layer coordinates of a transversal are x,y.
    // Its vector from layer 0 to 1 has planar component y-x.
    return j<36 ? (j%12)/3 : 4+sum((j-36)%9,neg((j-36)/9));
}
void check_linear_actions(){
    set<Row> found;
    for(int a=0;a<3;a++)for(int b=0;b<3;b++)
    for(int c=0;c<3;c++)for(int d=0;d<3;d++){
        if((a*d-b*c)%3==0)continue;
        Row p{};
        for(int i=0;i<4;i++){
            int q=-1;
            for(int j=0;j<4;j++){
                bool ok=true;
                for(int x=0;x<9;x++){
                    int y=(a*(x%3)+b*(x/3))%3 + 3*((c*(x%3)+d*(x/3))%3);
                    if((form(i,x)==0)!=(form(j,y)==0))ok=false;
                }
                if(ok){assert(q==-1);q=j;}
            }
            assert(q>=0);p[i]=q;
        }
        auto copy=p;sort(copy.begin(),copy.end());assert(copy==fixedOrder);
        found.insert(p);
    }
    assert(found.size()==24);
}
struct Space{
 U l[117]{};M nbrs[36]{};
 vector<M> classes;
 void init(){
    for(int i=0;i<3;i++)for(int d=0;d<4;d++)for(int x=0;x<9;x++)
        l[12*i+3*d+form(d,x)]|=1u<<(9*i+x);
    for(int x=0;x<9;x++)for(int y=0;y<9;y++)
        l[36+9*x+y]=(1u<<x)|(1u<<(9+y))|(1u<<(18+neg(sum(x,y))));
    U covered[27]{};
    for(U mask:l){
        assert(popcount(mask)==3);
        for(U p=mask;p;p&=p-1){
            int j=countr_zero(p);assert(!(covered[j]&mask));
            covered[j]|=mask^(1u<<j);
        }
    }
    for(int i=0;i<27;i++)assert(covered[i]==((1u<<27)-1) - (1u<<i));
    for(int i=0;i<36;i++)for(int j=0;j<117;j++)if(!(l[i]&l[j]))nbrs[i]|=bit(j);
    for(int i=0;i<12;i++)for(int j=12;j<24;j++)for(int k=24;k<36;k++){
        U left=((1u<<27)-1)^(l[i]|l[j]|l[k]);
        fill(left,bit(i)|bit(j)|bit(k));
    }
 }
 void fill(U left,M rows){
    if(!left){classes.push_back(rows);return;}
    int x=countr_zero(left);assert(x<9);
    for(int k=36+9*x;k<45+9*x;k++)if((l[k]&left)==l[k])fill(left^l[k],rows|bit(k));
 }
};
int pop(M);
struct Extension{
 vector<M> rows;
 struct Root{int j;M need;vector<int> choices;};
 array<Root,36> t;
 void init(const Space& g,const Pattern& p,bool forcedParallel){
    M cl[4]{};
    for(int i=0;i<36;i++)cl[p[i/12][i%12/3]]|=bit(i);
    for(int i=0;i<36;i++){
        int q=p[i/12][i%12/3]; M occupied=cl[q]^bit(i);
        assert(pop(occupied)==8 && (occupied & g.nbrs[i])==occupied);
        t[i]={i,g.nbrs[i]^occupied,{}};
        assert(pop(t[i].need)==72);
    }
    for(M r:g.classes){
        bool ok=true;for(auto mask:cl)if(pop(r&mask)>1)ok=false;
        if(!ok)continue;
        if(forcedParallel){
            unsigned used=0;
            for(M s=r;s;s&=s-1)used|=1u<<direction(first(s));
            if(popcount(used)!=9)continue;
        }
        for(M s=r&(bit(36)-1);s;s&=s-1)t[first(s)].choices.push_back(rows.size());
        rows.push_back(r);
    }
 }
};
int pop(M m){return popcount(uint64_t(m))+popcount(uint64_t(m>>64));}
struct Search{
 using B=vector<uint64_t>;
 int width;
 array<B,128> hit;
 vector<B> bad,mask;
 vector<M> rows;
 vector<int> ids;
 array<int,9> part{};
 vector<array<int,9>> solutions;
 bool truncated=false;
 int nodes=0,cap,keep;
 void restrictBy(const Extension& e,const array<int,9>& resolution){
    for(int i:resolution){
        M s=e.rows[i];
        // A distinct row may not share two line names. If both
        // anchors select the same row they share that exterior point.
        int except=-1;
        auto a=lower_bound(ids.begin(),ids.end(),i);
        if(a!=ids.end()&&*a==i)except=a-ids.begin();
        bool restore=except>=0 && ((mask[0][except/64]>>(except%64))&1);
        for(int k=0;k<width;k++){
            uint64_t seen=0,kill=0;
            for(M r=s;r;r&=r-1){uint64_t now=hit[first(r)][k];kill|=now&seen;seen|=now;}
            mask[0][k]&=~kill;
        }
        if(restore)mask[0][except/64]|=1ULL<<(except%64);
    }
 }
 void init(const Extension& e,const Extension::Root& t,int budget,int limit){
    ids=t.choices;assert(is_sorted(ids.begin(),ids.end()));cap=budget;keep=limit;
    width=(ids.size()+63)/64;
    for(auto&b:hit)b.assign(width,0);
    mask.assign(10,B(width));
    bad.assign(ids.size(),B(width));
    for(int i=0;i<int(ids.size());i++){
        M z=e.rows[ids[i]]^bit(t.j);assert((z&t.need)==z);hit[t.j][i/64]|=1ULL<<(i%64);
        rows.push_back(z);
        mask[0][i/64]|=1ULL<<(i%64);
        for(M s=z;s;s&=s-1)hit[first(s)][i/64]|=1ULL<<(i%64);
    }
    for(int i=0;i<int(ids.size());i++)for(M s=rows[i];s;s&=s-1){
        auto& v=hit[first(s)];
        for(int w=0;w<width;w++)bad[i][w]|=v[w];
    }
 }
 void gen(M left,int depth){
    if(++nodes>cap || int(solutions.size())>=keep){truncated=true;return;}
    if(!left||depth==9){
        if(!left&&depth==9)solutions.push_back(part);
        return;
    }
    int low=ids.size()+1,j=-1;
    for(M s=left;s;s&=s-1){
        int a=first(s),q=0;
        for(int w=0;w<width;w++)q+=popcount(hit[a][w]&mask[depth][w]);
        if(!q)return;
        if(q<low){low=q;j=a;}
    }
    for(int w=0;w<width;w++)for(auto v=hit[j][w]&mask[depth][w];v;v&=v-1){
        int i=w*64+countr_zero(v);part[depth]=ids[i];
        assert((left&rows[i])==rows[i]);
        for(int h=0;h<width;h++)mask[depth+1][h]=mask[depth][h]&~bad[i][h];
        gen(left^rows[i],depth+1);if(truncated)return;
    }
 }
};

// Synthetic resolutions check identical-row reuse and one shared block.
// A row intersecting a distinct selected row in two blocks must be removed.
void controls(){
    Extension e;
    for(int i=1;i<=9;i++)e.rows.push_back(bit(0)|bit(i));
    e.rows.push_back(bit(0)|bit(1)|bit(3));
    e.rows.push_back(bit(0)|bit(10));
    e.rows.push_back(bit(0)|bit(1)|bit(11));
    Extension::Root t{0,(bit(12)-1)^1,{0,1,2,3,4,5,6,7,8,9,10,11}};
    Search s;s.init(e,t,1000,50);
    s.restrictBy(e,{0,1,2,3,4,5,6,7,8});
    assert(s.mask[0][0]==(511|(1ULL<<10)));
    s.gen(bit(10)-2,0);assert(s.solutions.size()==1 && !s.truncated);
    s.solutions.clear();s.gen(t.need,0);assert(s.solutions.empty() && !s.truncated);
    s.cap=0;s.gen(t.need,0);assert(s.truncated);
}

vector<Row> directions(){
    vector<Row> out;
    Row p=fixedOrder;
    do{out.push_back(p);}while(next_permutation(p.begin(),p.end()));
    return out;
}
Pattern standard(Pattern p){
    Row inverse{};
    for(int d=0;d<4;d++)inverse[p[0][d]]=d;
    for(auto& a:p)for(int& v:a)v=inverse[v];
    return p;
}
Pattern minimum(const Pattern& p){
    auto best=p;
    Trip a=layers;
    do{
        for(auto b:directions()){
            Pattern alt{};
            for(int i=0;i<3;i++)for(int j=0;j<4;j++)alt[i][j]=p[a[i]][b[j]];
            best=min(best,standard(alt));
        }
    }while(next_permutation(a.begin(),a.end()));
    return best;
}
int main(){
    controls();check_linear_actions();Space g;g.init();assert(g.classes.size()==14580);cout<<"type1 "<<g.classes.size()<<endl;
    map<Pattern,int> cases;
    for(auto a:directions())for(auto b:directions())++cases[minimum({fixedOrder,a,b})];
    assert(cases.size()==15);cout<<"cases "<<cases.size()<<endl;
    int id=0,unresolved=0,represented=0;
    const Pattern aligned{fixedOrder,fixedOrder,fixedOrder};
    for(bool second:{false,true})for(auto [pattern,size]:cases){
        if(second!=(pattern==aligned))continue;
        represented+=size;
        Extension e;e.init(g,pattern,second);
        if(second)assert(e.rows.size()==7776 && !unresolved && id==14);
        cout<<id++<<" "<<size<<" ";
        for(auto& row:pattern){for(int x:row)cout<<x;cout<<" ";}
        cout<<"rows "<<e.rows.size()<<" ";
        vector<int> idx;
        for(int j=0;j<36;j+=3)idx.push_back(j);
        stable_sort(idx.begin(),idx.end(),[&](int a,int b){return e.t[a].choices.size()<e.t[b].choices.size();});
        bool done=false;
        for(int j:idx){
            auto& t=e.t[j];Search s;s.init(e,t,3000000,100000);s.gen(t.need,0);
            cout<<j<<":"<<s.ids.size()<<"/"<<s.solutions.size()<<(s.truncated?"*":"")<<" "<<flush;
            assert(!s.truncated);
            if(s.solutions.empty()){done=true;break;}
            vector<int> alive;for(int i=0;i<int(s.solutions.size());i++)alive.push_back(i);
            for(auto h:idx)if(h!=j){
                Search v;v.init(e,e.t[h],1000000,1);
                auto baseline=v.mask[0];
                vector<int> now;
                for(int i:alive){
                    v.mask[0]=baseline;v.nodes=0;v.truncated=false;v.solutions.clear();v.restrictBy(e,s.solutions[i]);
                    v.gen(e.t[h].need,0);
                    assert(!v.truncated||!v.solutions.empty());
                    if(!v.solutions.empty())now.push_back(i);
                }
                alive.swap(now);
                cout<<"+"<<h<<":"<<alive.size()<<" "<<flush;
                if(alive.empty()){done=true;break;}
            }
            break;
        }
        cout<<(done?"excluded":"OPEN")<<endl;
        if(!done)unresolved++;
    }
    assert(represented==576);
    cout<<"open "<<unresolved<<endl;
    return unresolved || id!=15 ? 1:0;
}
