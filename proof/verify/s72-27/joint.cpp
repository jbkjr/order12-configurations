#define TWO_ARC_LIBRARY
#include "../s72-twoarc-alt/check.cpp"
int main(){
    controls();
    int id,m,n,count=0;
    std::set<int> ids;
    while(std::cin>>id>>m>>n){
        assert(m==29 && n>0 && n<=130 && ids.insert(id).second);
        std::vector<Mask> blocks(n);
        for(auto& x:blocks)std::cin>>x;
        assert(std::cin);
        std::cout<<"representative "<<id<<" "<<std::flush;
        if(!Deck(std::move(blocks)).exclude())return 2;
        ++count;
    }
    assert(std::cin.eof() && count>0);
    std::cout<<"checked "<<count<<" representatives"<<std::endl;
}
