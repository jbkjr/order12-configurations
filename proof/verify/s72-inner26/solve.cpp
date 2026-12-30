#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
#ifdef NDEBUG
#error assertions required
#endif
using namespace std;
using M=__uint128_t;
using U=uint32_t;
M bit(int i){assert(i>=0&&i<128);return M(1)<<i;}
int first(M m){assert(m);return uint64_t(m)?countr_zero(uint64_t(m)):64+countr_zero(uint64_t(m>>64));}

struct Design{
 U full=(1u<<26)-1;
 vector<U> d;
 struct Item{M mask; U singles;};
 vector<Item> out,in;
 void read(){
    int pos[130];
    U D[130];for(int j=0;j<130;j++){cin>>D[j];assert(cin && D[j] && D[j]<=full && popcount(D[j])<=4);pos[j]=popcount(D[j])>=2?int(d.size()):-1;if(pos[j]>=0)d.push_back(D[j]);}
    int n,k;
    while(cin>>n>>k){
        U left=full;M a=0;
        for(int i=0;i<k;i++){
            int j;cin>>j;assert(cin && j>=0 && j<130 && pos[j]>=0 && (left&D[j])==D[j]);left^=D[j];a|=bit(pos[j]);
        }
        assert((n==10 || n==13) && popcount(left)==n-k);
        (n==10?out:in).push_back({a,left});
    }
    assert(cin.eof() && !in.empty());
 }
};
struct Extension{
 vector<U> d;
 vector<M> rows;
 vector<vector<int>> incident;
 struct Root{int j;M need;vector<int> choices;};
 vector<Root> tests;
 void extend(const Design& K,int idx){
    auto p=K.in[idx];
    d=K.d;
    U x=1u<<26;
    // A single new point creates a block for each singleton in its pencil.
    int name[26]{};
    for(M s=p.mask;s;s&=s-1)d[first(s)]|=x;
    for(U y=p.singles;y;y&=y-1){
        name[countr_zero(y)]=d.size();d.push_back(x|(y&-y));
    }
    assert(d.size()<=128);incident.resize(d.size());
    // Any actual exterior point shares one named or previously singleton line with x.
    // At a visible position with only one singleton, using that
    // singleton in p makes it unavailable as an unchanged part in q.
    U unique=0;
    for(U y=p.singles;y;y&=y-1){
        U m=y&-y;
        int n=0;for(U l:K.d)n+=bool(l&m);
        if(n==12)unique|=m;
    }
    for(auto q:K.out){
        M a=q.mask&p.mask;
        U forced=unique&q.singles;
        if(a){
            if(!(a&(a-1)) && !forced)rows.push_back(q.mask);
        } else for(U t=q.singles&p.singles;t;t&=t-1){
            if(!(forced & (forced-1)) && (!forced || forced==(t&-t)))
                rows.push_back(q.mask|bit(name[countr_zero(t)]));
        }
    }
    for(int i=0;i<int(rows.size());i++){
        U left=(1u<<27)-1;
        for(M s=rows[i];s;s&=s-1){
            int j=first(s);
            incident[j].push_back(i);
            assert((left&d[j])==d[j]);left^=d[j];
        }
        assert(popcount(left)+popcount(uint64_t(rows[i]))+popcount(uint64_t(rows[i]>>64))==10);
    }
    for(int j=0;j<int(d.size());j++)if(popcount(d[j])==4){
        M set=0;for(int i=0;i<int(d.size());i++)if(!(d[i]&d[j]))set|=bit(i);
        tests.push_back({j,set,incident[j]});
    }
    stable_sort(tests.begin(),tests.end(),[](auto&a,auto&b){return a.choices.size()<b.choices.size();});
 }
};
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

#include <cstdlib>
#include <ctime>
int main(int argc,char** argv){
    assert(argc==6);
    controls();
    Design K; K.read();
    int firstId=atoi(argv[1]),stop=atoi(argv[2]),budget=atoi(argv[3]),tries=atoi(argv[4]),step=atoi(argv[5]);
    if(stop<0)stop=int(K.in.size());
    assert(firstId>=0 && firstId<stop && stop<=int(K.in.size()));
    assert(budget>0 && budget<=25000000 && tries>0 && step>0);
    int unknown=0, tested=0;
    auto start=clock();
    for(int i=firstId;i<stop;i+=step){
        ++tested;
        Extension e;e.extend(K,i);
        assert(e.tests.size()>=2);
        cout<<i<<" "<<e.rows.size();
        bool ok=false;
        int maxroot=min(tries,int(e.tests.size()));
        for(int p=0;p<maxroot;p++){
            auto& anchor=e.tests[p];
            Search primary;primary.init(e,anchor,budget,2000000);
            primary.gen(anchor.need,0);
            if(primary.truncated)continue;
            auto& v=primary.solutions;
            cout<<" "<<anchor.j<<" "<<v.size();
            vector<int> alive;
            for(int h=0;h<int(v.size());h++)alive.push_back(h);
            for(int j=0;!alive.empty() && j<int(e.tests.size());j++){
                if(j==p)continue;
                Search s;auto& t=e.tests[j];s.init(e,t,1000000,1);
                auto initial=s.mask[0];vector<int> now;
                for(int a:alive){
                    s.mask[0]=initial;s.truncated=false;s.nodes=0;s.solutions.clear();s.restrictBy(e,v[a]);
                    s.gen(t.need,0);
                    assert(!s.truncated || !s.solutions.empty());
                    if(!s.solutions.empty())now.push_back(a);
                }
                alive.swap(now);cout<<" "<<t.j<<":"<<alive.size();
            }
            ok=alive.empty();
            if(!ok)cout<<" SURVIVES";
            break;
        }
        if(!ok){cout<<" OPEN";++unknown;}
        cout<<endl;
    }
    cerr<<firstId<<" "<<stop<<" "<<tested<<" open "<<unknown<<" cpu "<<double(clock()-start)/CLOCKS_PER_SEC<<endl;
    return unknown?2:0;
}
