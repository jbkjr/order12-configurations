#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <ctime>
#include <map>
#include <iostream>
#include <set>
#include <sstream>
#include <string>

#ifdef NDEBUG
#error Assertions must be enabled
#endif
#include <vector>

constexpr int point_count = 28;
constexpr int max_lines = 130;
constexpr int exterior_parts = 10;
constexpr int exterior_on_four = 9;
using Mask = std::uint32_t;
constexpr Mask witness = Mask{1} << (point_count - 1);
constexpr Mask base_points = witness - 1;
constexpr Mask all_points = base_points | witness;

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
    auto operator<=>(const Lines &) const = default;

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
            if (fewest <= 1)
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

class BaseMenu {
public:
    using Part = std::array<unsigned char, exterior_parts>;
    std::vector<Mask> traces;
    int nonsingleton_count;
    std::vector<Part> nine, ten;

    static std::vector<Mask> recover(const std::vector<Mask> &full) {
        std::vector<Mask> base;
        for (Mask mask : full) {
            Mask trace = mask & base_points;
            if (std::popcount(trace) >= 2)
                base.push_back(trace);
        }
        std::sort(base.begin(), base.end());
        assert(std::adjacent_find(base.begin(), base.end()) == base.end());
        return base;
    }

    explicit BaseMenu(std::vector<Mask> base) : traces(std::move(base)) {
        nonsingleton_count = static_cast<int>(traces.size());
        for (int id = 0; id < nonsingleton_count; ++id)
            for (Mask mask = traces[id]; mask; mask &= mask - 1)
                options[std::countr_zero(mask)].push_back(id);
        for (int i = 0; i < point_count - 1; ++i) {
            assert(options[i].size() <= 13);
            if (options[i].size() < 13) {
                options[i].push_back(static_cast<int>(traces.size()));
                traces.push_back(Mask{1} << i);
            }
        }
        assert(traces.size() < 256);
        Part current{};
        visit(base_points, 0, current);
        std::cout << "Base menus: " << nine.size() << " nine-part, "
                  << ten.size() << " ten-part\n" << std::flush;
    }

private:
    std::array<std::vector<int>, point_count - 1> options;

    void visit(Mask remaining, int count, Part &current) {
        if (!remaining) {
            if (count == exterior_parts - 1) nine.push_back(current);
            if (count == exterior_parts) ten.push_back(current);
            return;
        }
        if (std::popcount(remaining) > 4 * (exterior_parts - count))
            return;
        int pivot = std::countr_zero(remaining);
        for (int i : options[pivot]) {
            Mask mask = traces[i];
            if ((remaining & mask) != mask) continue;
            current[count] = static_cast<unsigned char>(i);
            visit(remaining ^ mask, count + 1, current);
        }
    }
};

class Deck {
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
        assert(nonempty_lines == max_lines && !four_roots.empty());
    }

    bool exclude(const BaseMenu &base, bool compare_direct) {
        assert(BaseMenu::recover(blocks) == std::vector<Mask>(
            base.traces.begin(), base.traces.begin() + base.nonsingleton_count));
        recording = compare_direct;
        build_partitions(base);
        recording = false;
        if (compare_direct) {
            auto expected = partition_sample;
            partition_sample.clear();
            recording = true;
            direct(all_points, exterior_parts, {});
            recording = false;
            std::sort(expected.begin(), expected.end());
            std::sort(partition_sample.begin(), partition_sample.end());
            assert(expected == partition_sample);
            assert(std::adjacent_find(expected.begin(), expected.end()) == expected.end());
            std::cout << "direct partition control " << expected.size() << " identically generated; ";
        }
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
    const std::vector<Mask> blocks;
    std::array<std::vector<int>, point_count> by_point;
    std::array<int, max_lines> root_index{};
    std::vector<Root> four_roots;
    std::vector<Lines> full_rows;
    std::uint64_t partition_count = 0, singleton_count = 0;

    bool recording = false;
    std::vector<Lines> partition_sample;

    void keep(const Lines &rows, bool singleton) {
        if (recording)
            partition_sample.push_back(rows);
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
    }

    void build_partitions(const BaseMenu &base) {
        constexpr int absent = -2, singleton = -1;
        std::vector<int> regular(base.traces.size(), absent);
        std::vector<int> extended(base.traces.size(), absent);
        for (int b = 0; b < static_cast<int>(base.traces.size()); ++b) {
            Mask trace = base.traces[b];
            if (std::popcount(trace) == 1 && by_point[std::countr_zero(trace)].size() < 13)
                regular[b] = singleton;
            int pivot = std::countr_zero(trace);
            for (int id : by_point[pivot]) {
                if (blocks[id] == trace)
                    regular[b] = id;
                if (blocks[id] == (trace | witness))
                    extended[b] = id;
            }
        }
        if (by_point[point_count - 1].size() < 13) {
            for (const auto &parts : base.nine) {
                Lines common;
                bool all_regular = true;
                for (int k = 0; k < exterior_parts - 1; ++k) {
                    auto r = regular[parts[k]];
                    if (r == absent) {
                        all_regular = false;
                        break;
                    }
                    if (r >= 0) common.add(r);
                }
                if (all_regular)
                    keep(common, true);
            }
        }
        for (const auto &parts : base.ten) {
            Lines common;
            int missing = 0, singles = 0;
            for (auto part : parts) {
                auto r = regular[part];
                if (r == absent) ++missing;
                if (r == singleton) ++singles;
                if (r >= 0) common.add(r);
            }
            if (missing > 1) continue;
            for (auto part : parts) {
                auto r = regular[part], e = extended[part];
                if (e == absent || (missing && r != absent)) continue;
                Lines choice = common;
                if (r >= 0) choice.erase(r);
                choice.add(e);
                keep(choice, singles - (r == singleton) > 0);
            }
        }
    }

    void direct(Mask remaining, int slots, Lines rows) {
        int count = std::popcount(remaining);
        if (count < slots || count > 4 * slots)
            return;
        if (!remaining) {
            partition_sample.push_back(rows);
            return;
        }
        int pivot = std::countr_zero(remaining);
        if (by_point[pivot].size() < 13)
            direct(remaining ^ (Mask{1} << pivot), slots - 1, rows);
        for (int id : by_point[pivot]) {
            Mask trace = blocks[id];
            if ((trace & remaining) == trace) {
                rows.add(id);
                direct(remaining ^ trace, slots - 1, rows);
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

int main() {
    controls();
    constexpr std::array<std::uint64_t, 3> keys{137481169751, 26048737627, 137758794071};
    constexpr std::array<int, 3> expected{590, 1999, 5545};
    std::array<int, 3> counts{}, opened{};
    int previous_group = -1;
    std::map<std::uint64_t, BaseMenu> prep;
    std::set<std::pair<std::uint64_t, int>> seen;
    for (std::string line; std::getline(std::cin, line);) {
        if (std::clock() > 280 * CLOCKS_PER_SEC) {
            std::cout << "CPU limit reached; exact checked counts " << counts[0] << " "
                      << counts[1] << " " << counts[2] << "\n";
            return 3;
        }
        std::istringstream input(line);
        std::uint64_t key;
        int case_id, n;
        input >> key >> case_id >> n;
        assert(input && case_id >= 0 && seen.emplace(key, case_id).second);
        auto key_pos = std::find(keys.begin(), keys.end(), key);
        assert(key_pos != keys.end() && n > 0 && n <= max_lines);
        int group = static_cast<int>(key_pos - keys.begin());
        assert(group == previous_group || group == previous_group + 1);
        std::vector<Mask> traces(n);
        for (auto &trace : traces) input >> trace;
        assert(input);
        input >> std::ws;
        assert(input.eof());
        if (group != previous_group) {
            if (previous_group >= 0)
                assert(counts[previous_group] == expected[previous_group]);
            prep.try_emplace(key, BaseMenu::recover(traces));
            previous_group = group;
        }
        std::cout << key << " case " << case_id << " ";
        if (!Deck(std::move(traces)).exclude(prep.at(key), counts[group] == 0 || counts[group] == 200))
            ++opened[group];
        ++counts[group];
        if (counts[group] % 100 == 0 || counts[group] == expected[group])
            std::cout << "checkpoint " << key << " checked " << counts[group] << " open "
                      << opened[group] << "\n" << std::flush;
    }
    assert(std::cin.eof() && counts == expected);
    std::cout << "checked " << counts[0] << " " << counts[1] << " " << counts[2]
              << "; open " << opened[0] << " " << opened[1] << " " << opened[2] << "\n";
    return (opened[0] || opened[1] || opened[2]) ? 2 : 0;
}
