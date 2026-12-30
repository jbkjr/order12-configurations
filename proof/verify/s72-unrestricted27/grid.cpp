// Two full affine grids, with collinear centers.
#define TWO_ARC_SEARCH_LIBRARY
#include "../s72-twoarc/joint.cpp"

struct Patterns{
 vector<vector<int>> by;
 Extension e;
 vector<int> order;
 void go(U left,int k,M q){
    if(!left){if(k==0)e.rows.push_back(q);return;}
    if(k<=0||popcount(left)>4*k||popcount(left)<k)return;
    int a=*find_if(order.begin(),order.end(),[&](int a){return left>>a&1;});
    for(int j:by[a])if((left&e.d[j])==e.d[j])go(left^e.d[j],k-1,q|bit(j));
    if(by[a].size()<13)go(left^(1u<<a),k-1,q);
 }
 void init(int m,int n){
    assert(n>0 && n<=128 && m==29);
    by.resize(m);e.d.resize(n);
    U full=(1u<<m)-1;
    vector<U> peers(m);
    for(int i=0;i<n;i++){
      U x;cin>>x;assert(cin && !(x&~full)&&popcount(x)>=2&&popcount(x)<=4);
      e.d[i]=x;
      for(U z=x;z;z&=z-1){
        int j=countr_zero(z);
        assert(!(x&peers[j]));peers[j]|=x^(1u<<j);by[j].push_back(i);
      }
    }
    int all=n;
    for(int a=0;a<m;a++){
      assert(by[a].size()<=13&&peers[a]==(full^(1u<<a)));
      all+=13-int(by[a].size());order.push_back(a);
    }
    assert(all==130);
    stable_sort(order.begin(),order.end(),[&](int a,int b){return by[a].size()>by[b].size();});
    go(full,10,0);
    e.incident.resize(n);
    for(int i=0;i<int(e.rows.size());i++)for(M s=e.rows[i];s;s&=s-1)e.incident[first(s)].push_back(i);
    for(int j=0;j<n;j++)if(popcount(e.d[j])==4){
        M need=0;
        for(int l=0;l<n;l++)if(!(e.d[l]&e.d[j]))need|=bit(l);
        e.tests.push_back({j,need,e.incident[j]});
    }
    stable_sort(e.tests.begin(),e.tests.end(),[](auto&a,auto&b){return a.choices.size()<b.choices.size();});
 }
};
int main(){
 controls();
 int i,m,n,open=0,aux=0,maxN=0,total=0,single=0;
 long long firstTotal=0,tried=0,witnessStops=0,nodeStopsWithWitness=0;
 int maxPrimaryNodes=0,maxSecondaryNodes=0;
 while(cin>>i>>m>>n){
    assert(i==total);total++; Patterns a; a.init(m,n);auto& e=a.e;
        assert(e.tests.size()>=2);
        auto& anchor=e.tests[0];
        Search primary;primary.init(e,anchor,25000000,2500000);
        primary.gen(anchor.need,0);
        maxPrimaryNodes=max(maxPrimaryNodes,primary.nodes);
        if(primary.truncated){
            cout<<i<<" limit "<<primary.solutions.size()<<" "<<primary.nodes
                <<" "<<(primary.nodes>primary.cap?"nodes":"solutions")<<endl;
            open++;continue;
        }
        auto& v=primary.solutions;
        firstTotal+=v.size();maxN=max(maxN,int(v.size()));
        if(v.empty())single++;
        cout<<i<<" "<<e.rows.size()<<" "<<anchor.j<<" "<<v.size();
        vector<int> alive;
        for(int h=0;h<int(v.size());h++)alive.push_back(h);
        for(int j=1;!alive.empty() && j<int(e.tests.size());j++){
            Search s;auto& t=e.tests[j];s.init(e,t,1000000,1);
            auto initial=s.mask[0];vector<int> now;
            for(int a:alive){
                s.mask[0]=initial;s.truncated=false;s.nodes=0;s.solutions.clear();s.restrictBy(e,v[a]);
                s.gen(t.need,0);
                ++tried;
                maxSecondaryNodes=max(maxSecondaryNodes,s.nodes);
                if(s.truncated) {
                    assert(!s.solutions.empty());
                    ++witnessStops;
                    nodeStopsWithWitness+=s.nodes>s.cap;
                }
                if(!s.solutions.empty())now.push_back(a);
            }
            alive.swap(now);cout<<" "<<t.j<<":"<<alive.size();
            aux=max(aux,j);
        }
        if(!alive.empty()){cout<<" OPEN";++open;}
        cout<<endl;
    }
    assert(cin.eof() && total==124);
    cout<<"cases "<<total<<" initial_empty "<<single<<" resolutions "<<firstTotal
        <<" maximum "<<maxN<<" tests "<<tried<<" most_extra "<<aux<<" open "<<open<<endl;
    cout<<"limits primary_nodes "<<maxPrimaryNodes<<" secondary_nodes "<<maxSecondaryNodes
        <<" witnessed_stops "<<witnessStops<<" node_stops_with_witness "<<nodeStopsWithWitness<<endl;
    return open ? 1:0;
}
