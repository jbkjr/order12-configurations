// Block-regularity condition on all six profiles at size 30.
#include <cstdint>
#include <cassert>
#include <algorithm>
#include <iostream>
#include <random>
#include <vector>
using namespace std;
using M=__uint128_t;
M bit(int i){return M(1)<<i;}
int fst(M m){return uint64_t(m)?__builtin_ctzll(uint64_t(m)):64+__builtin_ctzll(uint64_t(m>>64));}
int wt(M m){return __builtin_popcountll(uint64_t(m))+__builtin_popcountll(uint64_t(m>>64));}
using L=uint32_t;
constexpr L U=(1<<30)-1;
struct Data{
    L v[127];
    M inc[30],dis[127];
    int n;

    long long ticks;

    void start(){
        int d;cin>>d;assert(d==127);
        vector<L> b(d);
        for(L&x:b)cin>>x;
        n=0;
        for(int j:{4,3,2})for(L x:b)if(__builtin_popcount(x)==j)v[n++]=x;
        assert(cin&&n==127);
        assert(__builtin_popcount(v[35])==4&&__builtin_popcount(v[36])==3);
        assert(__builtin_popcount(v[99])==3&&__builtin_popcount(v[100])==2);
        L pairs[30]={};
        for(L p:v){assert(!(p&~U));for(L y=p;y;y&=y-1){
            int x=__builtin_ctz(y);assert(!(p&pairs[x]));pairs[x]|=p^(1u<<x);
        }}
        for(int x=0;x<30;x++)assert(pairs[x]==(U^(1u<<x)));
        fill_n(inc,30,0);
        for(int i=0;i<n;i++)for(L q=v[i];q;q&=q-1)inc[__builtin_ctz(q)]|=bit(i);
        for(M x:inc)assert(wt(x)==13);
        for(int i=0;i<n;i++){
            M z=bit(127)-1;
            for(L q=v[i];q;q&=q-1)z&=~inc[__builtin_ctz(q)];
            dis[i]=z;
            assert(wt(dis[i])==126-12*__builtin_popcount(v[i]));
        }
    }
    int base;
    vector<M> full;
    long long sols;
    void go(L left,M avail,M have){
        if(!left){
            full.push_back(have);
            return;
        }
        M y=0;int best=14;
        for(L q=left;q;q&=q-1){
            M r=inc[__builtin_ctz(q)]&avail;
            int k=wt(r);if(!k)return;
            if(k<best){best=k;y=r;if(k==1)break;}
        }
        for(;y;y&=y-1){
            int j=fst(y);
            go(left^v[j],avail&dis[j],have|bit(j));
        }
    }

    static constexpr int LEN=32;
    using R=array<uint64_t,LEN>;
    R use[128],remove[LEN*64];

    array<int,9> choice{};
    vector<array<int,9>> domain[36];vector<M> lists[36];

    void dfs(M togo,const R& live,int sz,int left){
        if(!left){assert(!togo);++sols;domain[base].push_back(choice);return;}
        int best=1000000,target=-1;
        for(M z=togo;z;z&=z-1){
            int c=fst(z),wt=0;
            for(int i=0;i<sz;i++)wt+=__builtin_popcountll(use[c][i]&live[i]);
            if(wt<best){if(!wt)return;best=wt;target=c;if(wt==1)break;}
        }
        if(target<0)return;
        ticks++;
        for(int i=0;i<sz;i++)for(auto a=use[target][i]&live[i];a;a&=a-1){
            R l;int j=i*64+__builtin_ctzll(a);
            for(int h=0;h<sz;h++)l[h]=live[h]&~remove[j][h];
            choice[left-1]=j;
            dfs(togo^full[j],l,sz,left-1);
        }
    }
    void check(int b){
        full.clear();base=b;domain[b].clear();
        go(U^v[b],dis[b],0);
        int sz=(full.size()+63)/64;assert(sz<=LEN);
        for(auto& a:use)a.fill(0);
        for(int i=0;i<full.size();i++)
            for(M z=full[i];z;z&=z-1)use[fst(z)][i/64]|=1ULL<<(i%64);
        for(int i=0;i<full.size();i++){
            remove[i].fill(0);
            for(M z=full[i];z;z&=z-1)
                for(int k=0;k<sz;k++)remove[i][k]|=use[fst(z)][k];
        }
        ticks=sols=0;
        R live;live.fill(~0ULL);dfs(dis[b],live,sz,9);lists[b]=full;
    }


    using V=uint64_t;
    vector<vector<int>> pairmap(int a,int b){
        assert(v[a]&v[b]);
        int n=domain[b].size(),l=(n+63)/64;
        assert(n);
        if(size_t(n)*domain[a].size()<=160000){
            vector<vector<int>> out(domain[a].size());
            for(int i=0;i<domain[a].size();i++)for(int j=0;j<n;j++){
                bool ok=true;
                for(int y:domain[a][i]){
                    for(int z:domain[b][j]){
                        M m=lists[a][y]&lists[b][z];
                        if(m&(m-1)){ok=false;break;}
                    }
                    if(!ok)break;
                }
                if(ok)out[i].push_back(j);
            }
            return out;
        }
        auto& A=lists[a];auto& B=lists[b];
        vector<vector<V>> at(B.size(),vector<V>(l)),valid(A.size(),vector<V>(l,~0ULL));
        for(int j=0;j<n;j++)for(int z:domain[b][j])at[z][j>>6]|=1ULL<<(j%64);
        for(int i=0;i<A.size();i++){
            auto& h=valid[i];
            for(int j=0;j<B.size();j++){
                M q=A[i]&B[j];
                if(q&(q-1))for(int k=0;k<l;k++)h[k]&=~at[j][k];
            }
            if(n%64)h.back()&=(1ULL<<(n%64))-1;
        }
        vector<vector<int>> out(domain[a].size());
        long long all=0;int pos=0,hi=0;
        for(int i=0;i<domain[a].size();i++){
            const V *p[9];int t=0;
            for(int x:domain[a][i])p[t++]=valid[x].data();
            for(int j=0;j<l;j++){
                V q=p[0][j]&p[1][j]&p[2][j]&p[3][j];
                if(!q)continue;
                q&=p[4][j]&p[5][j]&p[6][j]&p[7][j]&p[8][j];
                for(;q;q&=q-1)out[i].push_back((j<<6)+__builtin_ctzll(q));
            }
            all+=out[i].size();pos+=!out[i].empty();hi=max(hi,int(out[i].size()));
        }
        if(n>40000)cerr<<"pair "<<a<<" "<<b<<" links "<<all<<" nonempty "<<pos<<" max "<<hi<<endl;
        return out;
    }

    // 1: a pencil fails, 2: a pair fails, 3: a triangle fails, 4: left open.
    bool computed[36];
    bool pencil(int x){
        if(!computed[x]){
            check(x);computed[x]=true;
            if(sols>40000)cerr<<"large "<<x<<" "<<full.size()<<" "<<sols<<endl;
        }
        return domain[x].size()>0;
    }
    bool empty(const vector<vector<int>>& g){
        for(auto& x:g)if(!x.empty())return false;
        return true;
    }
    int run(){
        fill_n(computed,36,false);
        int tries=0;
        for(int x=0;x<36;x++)for(int y=x+1;y<36;y++)if(v[x]&v[y]){
            if(!pencil(x)||!pencil(y))return 1;
            auto xy=pairmap(x,y);if(empty(xy))return 2;
            for(int z=y+1;z<36;z++)if((v[z]&v[x])&&(v[z]&v[y])&&!(v[z]&v[x]&v[y])){
                if(!pencil(z))return 1;
                auto xz=pairmap(x,z);if(empty(xz))return 2;
                auto yz=pairmap(y,z);if(empty(yz))return 2;
                bool joint=false;
                for(int i=0;i<xy.size();i++)if(!xz[i].empty()){
                    for(int j:xy[i]){
                        auto& a=xz[i];auto& b=yz[j];
                        size_t k=0,h=0;
                        while(k<a.size()&&h<b.size()){
                            if(a[k]==b[h]){joint=true;break;}
                            if(a[k]<b[h])k++;else h++;
                        }
                        if(joint)break;
                    }
                    if(joint)break;
                }
                if(!joint)return 3;
                if(++tries>=16)return 4;
            }
        }
        return 4;
    }
};
int main(){
    Data d;int sum[5]={},n=0;string s;
    while(cin>>s&&s=="ex"){
        d.start();int c=d.run();
        sum[c]++;
        if(c==4)cout<<"unresolved "<<n<<endl;
        n++;if(n%5000==0)cerr<<n<<endl;
    }
    cout<<"total "<<n;
    for(int i=1;i<=4;i++)cout<<" "<<sum[i];cout<<endl;
    if(!cin.eof()||!n||sum[4])return 1;
    return 0;
}
