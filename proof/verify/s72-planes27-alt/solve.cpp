#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <set>
#include <sstream>
#include <string>

#ifdef NDEBUG
#error Assertions must be enabled
#endif
#include <vector>

#ifdef SUBPLANE
constexpr int point_count = 28;
#else
constexpr int point_count = 27;
#endif
constexpr int max_lines = 130;
constexpr int exterior_parts = 10;
constexpr int exterior_on_four = 9;
using Mask = std::uint32_t;
constexpr Mask all_points = (Mask{1} << point_count) - 1;

struct Lines {
    std::array<std::uint64_t, 3> word{};

    void add(int id) { word[id / 64] |= std::uint64_t{1} << (id % 64); }
    void erase(int id) { word[id / 64] &= ~(std::uint64_t{1} << (id % 64)); }
    bool empty() const { return (word[0] | word[1] | word[2]) == 0; }
    bool overlaps(const Lines &other) const {
        return (word[0] & other.word[0]) || (word[1] & other.word[1]) || (word[2] & other.word[2]);
    }
    int common(const Lines &other) const {
        return std::popcount(word[0] & other.word[0]) + std::popcount(word[1] & other.word[1])
             + std::popcount(word[2] & other.word[2]);
    }
    Lines without(const Lines &other) const {
        return {{word[0] & ~other.word[0], word[1] & ~other.word[1], word[2] & ~other.word[2]}};
    }
    bool operator==(const Lines &) const = default;

    template<class Visit> void each(Visit visit) const {
        for (int i = 0; i < 3; ++i)
            for (auto b = word[i]; b; b &= b - 1)
                visit(64 * i + std::countr_zero(b));
    }
};

bool compatible(const Lines &left, const Lines &right) {
    return left == right || left.common(right) <= 1;
}

class Cover {
public:
    Lines universe;
    std::vector<Lines> rows;

    void index() {
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            assert(!rows[i].empty() && rows[i].without(universe).empty());
            rows[i].each([&](int line) { by_line[line].push_back(i); });
        }
    }

    template<class Accept>
    bool exists(int slots, const std::vector<unsigned char> &enabled, Accept accept) const {
        std::array<int, exterior_on_four> picked{};
        assert(enabled.size() == rows.size() && 0 <= slots && slots <= exterior_on_four);
        return rec(universe, slots, 0, enabled, picked, accept);
    }

private:
    std::array<std::vector<int>, max_lines> by_line;

    template<class Accept>
    bool rec(const Lines &remaining, int slots, int chosen, const std::vector<unsigned char> &enabled,
             std::array<int, exterior_on_four> &picked, Accept &accept) const {
        if (remaining.empty())
            return slots == 0 && accept(picked, chosen);
        if (!slots)
            return false;

        Lines used = universe.without(remaining);
        int pivot = -1;
        int fewest = static_cast<int>(rows.size()) + 1;
        remaining.each([&](int id) {
            if (pivot >= 0 && fewest <= 1)
                return;
            int count = 0;
            for (int i : by_line[id])
                if (enabled[i] && !rows[i].overlaps(used))
                    if (++count >= fewest)
                        return;
            pivot = id;
            fewest = count;
        });
        if (fewest == 0)
            return false;

        assert(pivot >= 0);
        for (int i : by_line[pivot])
            if (enabled[i] && !rows[i].overlaps(used)) {
                picked[chosen] = i;
                if (rec(remaining.without(rows[i]), slots - 1, chosen + 1, enabled, picked, accept))
                    return true;
            }
        return false;
    }
};

struct Root {
    int line_id;
    Cover cover;
    std::vector<int> full_rows;
};

std::vector<unsigned char> compatible_rows(const std::vector<Lines> &full_rows,
                                           const Root &first,
                                           const std::array<int, exterior_on_four> &picked,
                                           int count, const Root &other) {
    std::vector<unsigned char> enabled(other.full_rows.size(), 1);
    for (std::size_t row = 0; row < other.full_rows.size(); ++row)
        for (int i = 0; i < count; ++i)
            if (!compatible(full_rows[first.full_rows[picked[i]]], full_rows[other.full_rows[row]])) {
                enabled[row] = 0;
                break;
            }
    return enabled;
}

bool arc = point_count==28;
class Deck {
    int holes = 0;
public:
    explicit Deck(std::vector<Mask> traces) : blocks(std::move(traces)) {
        assert(blocks.size() <= max_lines);
        std::set<Mask> distinct;
        std::array<std::array<int, point_count>, point_count> pairs{};
        for (int id = 0; id < static_cast<int>(blocks.size()); ++id) {
            Mask mask = blocks[id];
            assert(mask && (mask & ~all_points) == 0);
            assert(std::popcount(mask) >= 2 && std::popcount(mask) <= 4);
            assert(distinct.insert(mask).second);
            if (std::popcount(mask) == 4) {
                four_roots.push_back({id, {}, {}});
                root_index[id] = static_cast<int>(four_roots.size()) - 1;
            }
            for (Mask left = mask; left; left &= left - 1) {
                int i = std::countr_zero(left);
                by_point[i].push_back(id);
                for (Mask right = left & (left - 1); right; right &= right - 1)
                    ++pairs[i][std::countr_zero(right)];
            }
        }
        int nonempty_lines = static_cast<int>(blocks.size());
        for (int p = 0; p < point_count; ++p) {
            assert(by_point[p].size() <= 13);
            nonempty_lines += 13 - static_cast<int>(by_point[p].size());
            for (int q = p + 1; q < point_count; ++q)
                assert(pairs[p][q] == 1);
        }
        assert(nonempty_lines <= max_lines && !four_roots.empty());
        holes=max_lines-nonempty_lines; if(arc)assert(holes==0);
        if(!arc)for(int p=0;p<point_count && blocks.size()<128;p++){
            if(by_point[p].size()==12){
                by_point[p].push_back(int(blocks.size()));
                blocks.push_back(Mask{1}<<p);
            }
        }
    }

    bool exclude() {
        partition(all_points, exterior_parts, {}, false);
        for (Root &root : four_roots) {
            for (int id = 0; id < static_cast<int>(blocks.size()); ++id)
                if ((blocks[id] & blocks[root.line_id]) == 0)
                    root.cover.universe.add(id);
            for (int i : root.full_rows) {
                Lines mask = full_rows[i];
                mask.erase(root.line_id);
                root.cover.rows.push_back(mask);
            }
            root.cover.index();
        }
        std::sort(four_roots.begin(), four_roots.end(), [](const Root &a, const Root &b) {
            if (a.full_rows.size() == b.full_rows.size()) return a.line_id < b.line_id;
            return a.full_rows.size() < b.full_rows.size();
        });
        const Root &first = four_roots.front();
        std::uint64_t resolutions = 0;
        std::vector<std::uint64_t> failures(four_roots.size(), 0);
        const std::vector<unsigned char> allow_all(first.full_rows.size(), 1);
        bool open = first.cover.exists(exterior_on_four, allow_all,
            [&](const auto &picked, int size) {
                ++resolutions;
                assert(size == exterior_on_four);
                for (std::size_t i = 1; i < four_roots.size(); ++i) {
                    const Root &other = four_roots[i];
                    auto enabled = compatible_rows(full_rows, first, picked, size, other);
                    if (!other.cover.exists(exterior_on_four, enabled, [](const auto &, int) { return true; })) {
                        ++failures[i];
                        return false;
                    }
                }
                return true;
            });
        std::cout << "partitions " << partition_count << " with singleton " << singleton_count
                  << " four-roots " << four_roots.size()
                  << " first " << first.line_id << " first partitions " << first.full_rows.size()
                  << " first resolutions " << resolutions;
        for (std::size_t i = 1; i < four_roots.size(); ++i)
            if (failures[i])
                std::cout << " failed@" << four_roots[i].line_id << "=" << failures[i];
        std::cout << (open ? " OPEN" : " EXCLUDED") << '\n' << std::flush;
        return !open;
    }

private:
    std::vector<Mask> blocks;
    std::array<std::vector<int>, point_count> by_point;
    std::array<int, max_lines> root_index{};
    std::vector<Root> four_roots;
    std::vector<Lines> full_rows;
    std::uint64_t partition_count = 0, singleton_count = 0;

    void partition(Mask remaining, int slots, Lines rows, bool singleton) {
        int count = std::popcount(remaining);
        if (count+holes < slots || count > 4 * slots)
            return;
        if (!remaining) {
            ++partition_count;
            singleton_count += singleton;
            int index = static_cast<int>(full_rows.size());
            bool rooted = false;
            rows.each([&](int id) {
                if (std::popcount(blocks[id]) == 4) {
                    four_roots[root_index[id]].full_rows.push_back(index);
                    rooted = true;
                }
            });
            if (rooted)
                full_rows.push_back(rows);
            return;
        }
        int pivot = std::countr_zero(remaining);
        if (by_point[pivot].size() < 13)
            partition(remaining ^ (Mask{1} << pivot), slots - 1, rows, true);
        for (int id : by_point[pivot]) {
            Mask trace = blocks[id];
            if ((trace & remaining) == trace) {
                rows.add(id);
                partition(remaining ^ trace, slots - 1, rows, singleton);
                rows.erase(id);
            }
        }
    }
};

Lines set(std::initializer_list<int> ids) {
    Lines result;
    for (int id : ids) result.add(id);
    return result;
}

void controls() {
    Cover cover;
    cover.universe = set({1, 63, 64, 129});
    cover.rows = {set({1, 63}), set({64, 129}), set({1, 64}), set({63, 129})};
    cover.index();
    int resolutions = 0;
    assert(!cover.exists(2, {1, 1, 1, 1}, [&](const auto &, int) { ++resolutions; return false; }));
    assert(resolutions == 2);
    assert(cover.exists(2, {1, 1, 0, 0}, [](const auto &, int) { return true; }));
    assert(!cover.exists(2, {1, 0, 1, 0}, [](const auto &, int) { return true; }));
    assert(!cover.exists(1, {1, 1, 1, 1}, [](const auto &, int) { return true; }));
    assert(compatible(set({1, 63, 64}), set({1, 63, 64})));
    assert(compatible(set({1, 63, 64}), set({1, 66})));
    assert(!compatible(set({1, 63, 64}), set({1, 64, 66})));
    const std::vector<Lines> full_rows = {set({10, 11, 1}), set({10, 2, 3}),
                                         set({11, 2, 4}), set({11, 2, 3})};
    Root first{10, {}, {0, 1}};
    const std::array<int, exterior_on_four> picked{0, 1};
    Root positive{11, {}, {0, 2}};
    positive.cover.universe = set({10, 1, 2, 4});
    positive.cover.rows = {set({10, 1}), set({2, 4})};
    positive.cover.index();
    const auto accepted = [](const auto &, int) { return true; };
    assert(positive.cover.exists(2, compatible_rows(full_rows, first, picked, 2, positive), accepted));
    Root negative{11, {}, {0, 3}};
    negative.cover.universe = set({10, 1, 2, 3});
    negative.cover.rows = {set({10, 1}), set({2, 3})};
    negative.cover.index();
    assert(negative.cover.exists(2, {1, 1}, accepted));
    assert(!negative.cover.exists(2, compatible_rows(full_rows, first, picked, 2, negative), accepted));
    std::cout << "exact-cover and paired-root positive and negative controls passed\n";
}


int main(int argc, char **argv) {
  assert(argc==1 || (arc&&argc==2));
  int first=argc==1?0:std::stoi(argv[1]);
  int expected=arc?108:27;
  assert(first>=0&&first<expected);
  controls();
  Cover c;
  const auto yes=[](const auto&,int){return true;};
  c.universe=set({1});
  assert(!c.exists(1,{},yes));
  uint64_t id=0;int m=0,n=0,count=0;
  while(std::cin>>id>>m>>n){
    assert(m==point_count && n>0 && n<=130);
    std::vector<Mask> traces(n);
    for(auto& x:traces)std::cin>>x;
    assert(std::cin);
    if(arc)assert(id==uint64_t(count));
    if(count<first){++count;continue;}
    std::cout<<"id "<<id<<" ";
    if(!Deck(std::move(traces)).exclude())return 2;
    ++count;
  }
  assert(std::cin.eof() && count==expected);
  if(first)std::cout<<"suffix "<<first<<" through "<<count-1<<'\n';
  else std::cout<<"excluded "<<count<<'\n';
}
