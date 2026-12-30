// Adapt the independent direct-partition solver to thirty visible points.
#define TWO_ARC_LIBRARY
#include "build/deck.cpp"

int main() {
    controls();
    Cover no_rows;
    const auto yes=[](const auto&,int){return true;};
    assert(no_rows.exists(0,{},yes));
    assert(!no_rows.exists(1,{},yes));
    no_rows.universe=set({5});
    assert(!no_rows.exists(0,{},yes));
    assert(!no_rows.exists(1,{},yes));
    int n, id, positions, count=0;
    while(std::cin >> id >> positions >> n) {
        assert(id==count && positions==point_count && n>0 && n<=max_lines);
        std::vector<Mask> traces(n);
        for(auto& x:traces)std::cin>>x;
        assert(std::cin);
        std::cout<<"id "<<id<<" ";
        if(!Deck(std::move(traces)).exclude())return 2;
        ++count;
    }
    assert(std::cin.eof() && count==756 && point_count==31);
    std::cout<<"excluded "<<count<<'\n';
}
