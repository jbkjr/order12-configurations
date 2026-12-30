// Stabilizers of residual masks in PGL(4,3) by images of a basis.
#include <algorithm>
#include <cassert>
#include <set>
#include <vector>
#include <iostream>
#include <array>
#include <bit>
using namespace std;
using U=uint64_t;
U b(int i){return U(1)<<i;}
using Point=array<int,4>;
Point V[40];
int ind[81];
int rankof(Point a){return 27*a[0]+9*a[1]+3*a[2]+a[3];}
int main(){
    int n=0;ind[0]=-1;
    for(int i=1;i<81;i++){
        Point x={i/27,i/9%3,i/3%3,i%3};
        auto a=find_if(x.begin(),x.end(),[](int t){return t!=0;});
        if(*a==1){
            V[n]=x;ind[i]=n;
            for(int&t:x)t=t*2%3;
            ind[rankof(x)]=n++;
        }
    }
    assert(n==40);
    U X;
    while(cin>>X){
        vector<int> u;for(int i=0;i<40;i++)if(X>>i&1)u.push_back(i);
        Point e[4]{};
        auto construct=[&](int i){
            Point x{};
            for(int j=0;j<4;j++)for(int k=0;k<4;k++)
                x[k]+=V[i][j]*e[j][k];
            for(int& t:x)t%=3;
            return ind[rankof(x)];
        };
        array<int,40> inverse{};
        bool found=false;
        for(auto a:u)for(auto c:u)for(auto d:u)for(auto f:u){
            if(found || !(a<c&&c<d&&d<f))continue;
            e[0]=V[a];e[1]=V[c];e[2]=V[d];e[3]=V[f];
            U m=0;
            for(int i=0;i<40;i++){int z=construct(i);if(z<0)break;m|=b(z);inverse[z]=i;}
            if(popcount(m)==40)found=true;
        }
        assert(found);
        set<array<int,40>> stab;
        for(int a:u)for(int c:u)for(int d:u)for(int f:u) {
            if(popcount(b(a)|b(c)|b(d)|b(f))!=4)continue;
            for(int mask=0;mask<8;mask++){
                e[0]=V[a];e[1]=V[c];e[2]=V[d];e[3]=V[f];
                for(int j=1;j<4;j++)if(mask>>(j-1)&1)for(int& t:e[j])t=t*2%3;
                U z=0;
                for(int j:u){
                    int x=construct(inverse[j]);
                    if(x<0 || !(X&b(x)))break;
                    z|=b(x);
                }
                if(z!=X)continue;
                array<int,40> p{};
                U full=0;
                for(int j=0;j<40;j++){
                    int x=construct(inverse[j]);if(x<0)break;
                    full|=b(x);p[j]=x;
                }
                if(popcount(full)==40)stab.insert(p);
            }
        }
        assert(!stab.empty());
        cout<<X<<" "<<stab.size()<<"\n";
        for(auto p:stab){for(auto j:p)cout<<j<<" ";cout<<"\n";}
    }
}
