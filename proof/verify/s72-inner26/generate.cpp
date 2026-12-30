// Enumeration for the 14-deletion case.
#include <bit>
#include <unordered_set>
#include <numeric>
#ifdef NDEBUG
#error assertions required
#endif
#include <array>
#include <vector>
#include <algorithm>
#include <iostream>
#include <cassert>
using namespace std;
using U=uint32_t;
using M=__uint128_t;
M bit(int i){assert(i>=0 && i<128);return M(1)<<i;}
int first(M r){assert(r);return uint64_t(r)?countr_zero(uint64_t(r)):64+countr_zero(uint64_t(r>>64));}
int countBits(M r){return popcount(uint64_t(r))+popcount(uint64_t(r>>64));}
struct Hash{
    size_t operator()(M r)const{return uint64_t(r) ^ rotl(uint64_t(r>>64)*0x9e3779b97f4a7c15ULL,31);}
};
struct Data{
    U D[130], mpos[130];
    vector<int> I[26];
    M F[14]{};
    int id[130],rev[130];
    int k=0;
    vector<M> inner,outer;
    int inside=0;
    vector<int> order;
    void enumerate(U rem,int n,M t){
        if(!rem){
            if(n)return;
            if(inside){
                for(M z:F)if(z==t)return;
                inner.push_back(t);
            }else outer.push_back(t);
            return;
        }
        if(popcount(rem)<n || popcount(rem)>n*(inside?3:4))return;
        int x=*find_if(order.begin(),order.end(),[&](int i){return rem>>i&1;});
        for(int i:I[x])if((D[i]&rem)==D[i]&&(!inside||popcount(D[i])!=4))enumerate(rem^D[i],n-1,t|bit(id[i]));
        if(I[x].size()<13)enumerate(rem^(1u<<x),n-1,t);
    }
    void init(){
        for(int j=0;j<130;j++){
            cin>>D[j]>>mpos[j];
            assert(cin&&D[j]&&popcount(D[j])+popcount(mpos[j])==4);
            if(popcount(D[j])==1)continue;
            assert(k<128);
            id[j]=k;rev[k]=j;
            for(U s=D[j];s;s&=s-1)I[countr_zero(s)].push_back(j);
            for(U s=mpos[j];s;s&=s-1)F[countr_zero(s)]|=bit(k);
            ++k;
        }
        for(int i=0;i<26;i++)order.push_back(i);
        stable_sort(order.begin(),order.end(),[&](int x,int y){return I[x].size()>I[y].size();});
        inside=0;enumerate((1u<<26)-1,10,0);
        inside=1;enumerate((1u<<26)-1,13,0);
    }
    void write(int a,M z){
        cout<<a<<" "<<popcount(uint64_t(z))+popcount(uint64_t(z>>64));
        for(M u=z;u;u&=u-1)cout<<" "<<rev[first(u)];
        cout<<"\n";
    }
    void run(uint64_t X){
        init();
        int g;cin>>g;assert(cin && g>0 && g<=144);
        vector<array<int,128>> perms(g);
        for(auto& p:perms){
            for(int i=0;i<130;i++){
                int y;cin>>y;assert(cin && 0<=y && y<130);
                assert(popcount(D[i])==popcount(D[y]));
                if(popcount(D[i])>=2)p[id[i]]=id[y];
            }
        }
        for(int x=0;x<14;x++){
            assert(countBits(F[x])>=2);
            for(int y=0;y<x;y++)assert(F[x]!=F[y]);
        }
        unordered_set<M,Hash> todo(inner.begin(),inner.end());
        assert(todo.size()==inner.size());
        M triples=0;
        for(int i=0;i<k;i++)if(popcount(D[rev[i]])==3)triples|=bit(i);
        vector<M> reps,hits;
        for(M z:inner){
            if(!todo.count(z))continue;
            M all=0;vector<M> orb;
            for(auto &p:perms){
                M image=0;
                for(M s=z;s;s&=s-1)image|=bit(p[first(s)]);
                all|=image;orb.push_back(image);
            }
            sort(orb.begin(),orb.end());
            orb.erase(unique(orb.begin(),orb.end()),orb.end());
            assert(binary_search(orb.begin(),orb.end(),z));
            for(M q:orb){size_t r=todo.erase(q);assert(r==1);}
            reps.push_back(z);hits.push_back(all);
        }
        assert(todo.empty());
        // One witness must occur at the fourth point of a chosen triple,
        // or have singleton count at most / at least its average.
        vector<int> cnt(k+2,0);
        for(int i=0;i<int(reps.size());i++){
            for(M z=hits[i]&triples;z;z&=z-1)cnt[first(z)]++;
            int left=(13-countBits(reps[i]))*14;
            cnt[k]+=left<=3*(130-k);
            cnt[k+1]+=left>=3*(130-k);
        }
        int q=k;
        for(int i=0;i<k+2;i++)if((i>=k||bool(triples&bit(i)))&&cnt[i]<cnt[q])q=i;
        cerr<<X<<" group "<<g<<" outer "<<outer.size()<<" inner "<<inner.size()<<" reps "<<reps.size()<<" rule "<<(q>=k?(k-1-q):rev[q])<<" selected "<<cnt[q]<<" avg_low "<<cnt[k]<<" avg_high "<<cnt[k+1]<<endl;
        for(U d:D)cout<<d<<" ";
        cout<<"\n";
        for(M z:outer)write(10,z);
        int used=0;
        for(int i=0;i<int(reps.size());i++){
            int left=(13-countBits(reps[i]))*14;
            bool ok=q<k?bool(hits[i]&bit(q)):q==k?left<=3*(130-k):left>=3*(130-k);
            if(ok){write(13,reps[i]);used++;}
        }
        assert(used==cnt[q]);
    }
};
int main(){uint64_t x;cin>>x;Data a;a.run(x);}
