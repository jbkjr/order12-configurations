#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <ctime>
#include <chrono>
#include <stdexcept>
#include <map>
#include <iostream>
#include <set>
#include <sstream>
#include <string>

#ifdef NDEBUG
#error Assertions must be enabled
#endif
#include <vector>

constexpr int point_count = 27;
constexpr int max_lines = 130;
constexpr int exterior_parts = 10;
constexpr int exterior_on_four = 9;
using Mask = std::uint32_t;
constexpr Mask witness = Mask{1} << (point_count - 1);
constexpr Mask base_points = witness - 1;
constexpr Mask all_points = base_points | witness;

struct Limit {};
std::clock_t case_end;
std::time_t wall_end;
std::uint64_t nodes = 0;
void charge() {
    if ((++nodes & 4095) == 1 &&
        (std::clock() >= case_end || std::time(nullptr) >= wall_end)) throw Limit{};
}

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
    using Word = std::uint64_t;

    void index() {
        width = (rows.size() + 63) / 64;
        hit.assign(max_lines * width, 0);
        overlap.assign(rows.size() * width, 0);
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            assert(!rows[i].empty() && rows[i].without(universe).empty());
            rows[i].each([&](int line) { hit[line * width + i / 64] |= Word(1) << (i % 64); });
        }
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            rows[i].each([&](int line) {
                for (int w = 0; w < width; ++w)
                    overlap[i * width + w] |= hit[line * width + w];
            });
        }
        for (auto &frame : scratch) frame.resize(width);
    }

    template<class Accept>
    bool exists(int slots, const std::vector<unsigned char> &enabled, Accept accept) const {
        assert(enabled.size() == rows.size());
        std::vector<Word> bits(width, 0);
        for (int i = 0; i < static_cast<int>(enabled.size()); ++i)
            if (enabled[i]) bits[i / 64] |= Word(1) << (i % 64);
        return exists_bits(slots, bits, accept);
    }

    template<class Accept>
    bool exists_bits(int slots, const std::vector<Word> &enabled, Accept accept) const {
        std::array<int, exterior_on_four> picked{};
        assert(int(enabled.size()) == width && 0 <= slots && slots <= exterior_on_four);
        scratch[0] = enabled;
        return rec(universe, slots, 0, picked, accept);
    }

private:
    int width = 0;
    std::vector<Word> hit, overlap;
    mutable std::array<std::vector<Word>, exterior_on_four + 1> scratch;

    template<class Accept>
    bool rec(const Lines &remaining, int slots, int chosen,
             std::array<int, exterior_on_four> &picked, Accept &accept) const {
        charge();
        if (remaining.empty())
            return slots == 0 && accept(picked, chosen);
        if (!slots || !width)
            return false;
        const Word *active = scratch[chosen].data();
        int pivot = -1;
        int fewest = static_cast<int>(rows.size()) + 1;
        remaining.each([&](int id) {
            if (fewest <= 1) return;
            const Word *column = hit.data() + id * width;
            int count = 0;
            for (int w = 0; w < width; ++w)
                count += std::popcount(active[w] & column[w]);
            if (count < fewest) {
                pivot = id;
                fewest = count;
            }
        });
        if (fewest == 0) return false;
        assert(pivot >= 0);
        const Word *column = hit.data() + pivot * width;
        for (int w = 0; w < width; ++w)
            for (Word b = active[w] & column[w]; b; b &= b - 1) {
                const int i = w * 64 + std::countr_zero(b);
                picked[chosen] = i;
                if (slots == 1) {
                    if (rows[i] == remaining && accept(picked, chosen + 1)) return true;
                    continue;
                }
                Word *next = scratch[chosen + 1].data();
                const Word *remove = overlap.data() + i * width;
                for (int j = 0; j < width; ++j) next[j] = active[j] & ~remove[j];
                if (rec(remaining.without(rows[i]), slots - 1, chosen + 1, picked, accept)) return true;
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
        std::cerr << "Base menus: " << nine.size() << " nine-part, "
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

    bool exclude(const BaseMenu &base, bool compare_direct, bool count_only) {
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
            std::cerr << "direct partition control " << expected.size() << " identically generated; ";
        }
        std::sort(four_roots.begin(), four_roots.end(), [](const Root &a, const Root &b) {
            if (a.full_rows.size() == b.full_rows.size()) return a.line_id < b.line_id;
            return a.full_rows.size() < b.full_rows.size();
        });
        Root &first = four_roots.front();
        index_root(first);
        std::vector<bool> indexed(four_roots.size(), false);
        std::uint64_t resolutions = 0;
        std::vector<std::uint64_t> failures(four_roots.size(), 0);
        const std::vector<unsigned char> allow_all(first.full_rows.size(), 1);
        std::vector<std::vector<std::vector<Cover::Word>>> incompatibility(four_roots.size());
        for (std::size_t i = 1; i < four_roots.size(); ++i)
            incompatibility[i].resize(first.full_rows.size());
        bool open = first.cover.exists(exterior_on_four, allow_all,
            [&](const auto &picked, int size) {
                ++resolutions;
                assert(size == exterior_on_four);
                if (count_only) return false;
                for (std::size_t i = 1; i < four_roots.size(); ++i) {
                    Root &other = four_roots[i];
                    if (!indexed[i]) {
                        index_root(other);
                        indexed[i] = true;
                    }
                    const auto width = (other.full_rows.size() + 63) / 64;
                    std::vector<Cover::Word> enabled(width, ~Cover::Word(0));
                    if (width && other.full_rows.size() % 64)
                        enabled.back() = (Cover::Word(1) << (other.full_rows.size() % 64)) - 1;
                    for (int k = 0; k < size; ++k) {
                        int source = picked[k];
                        auto &allow = incompatibility[i][source];
                        if (allow.empty()) {
                            allow.resize(width);
                            for (std::size_t j = 0; j < other.full_rows.size(); ++j) {
                                if (compatible(full_rows[first.full_rows[source]],
                                               full_rows[other.full_rows[j]]))
                                    allow[j / 64] |= Cover::Word(1) << (j % 64);
                            }
                        }
                        for (std::size_t j = 0; j < width; ++j)
                            enabled[j] &= allow[j];
                    }
                    if (!other.cover.exists_bits(exterior_on_four, enabled,
                                                [](const auto &, int) { return true; })) {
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
        std::cout << (count_only ? " COUNTED" : (open ? " OPEN" : " EXCLUDED"));
        std::cout << std::flush;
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

    void index_root(Root &root) {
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

int main(int argc, char **argv) {
    assert(argc == 3);
    const int seconds = std::stoi(argv[1]);
    wall_end = static_cast<std::time_t>(std::stoll(argv[2]));
    case_end = std::clock() + seconds * CLOCKS_PER_SEC;
    controls();
    std::map<std::uint64_t, BaseMenu> prep;
    std::map<std::uint64_t, std::array<Mask, max_lines>> source;
    std::map<std::uint64_t, unsigned> counts;
    std::set<std::tuple<std::uint64_t, int, bool>> seen;
    for (std::string line; std::getline(std::cin, line);) {
        if (std::time(nullptr) >= wall_end) return 3;
        std::istringstream input(line);
        std::string record;
        std::uint64_t key;
        input >> record >> key;
        assert(input);
        if (record == "GROUP") {
            std::array<Mask, max_lines> table{};
            for (auto &trace : table) {
                input >> trace;
                assert(input && trace && !(trace & ~base_points) && std::popcount(trace) <= 4);
            }
            assert(source.emplace(key, table).second);
            std::vector<Mask> original(table.begin(), table.end());
            prep.try_emplace(key, BaseMenu::recover(original));
        } else {
            const bool count_only = record == "COUNT";
            assert(count_only || record == "CASE");
            int id, length;
            input >> id >> length;
            assert(input && id >= 0 && length >= 0 && length <= 13 && seen.emplace(key,id,count_only).second);
            const auto &table = source.at(key);
            std::array<bool, max_lines> extended{};
            std::array<int, point_count - 1> singleton_count{};
            for (Mask trace : table)
                if (std::popcount(trace) == 1)
                    ++singleton_count[std::countr_zero(trace)];
            Mask remaining = base_points;
            for (int i = 0; i < length; ++i) {
                int ln;
                input >> ln;
                assert(input && ln >= 0 && ln < max_lines && !extended[ln]);
                const Mask trace = table[ln];
                assert(std::popcount(trace) >= 2 && std::popcount(trace) <= 3);
                assert((trace & remaining) == trace);
                remaining ^= trace;
                extended[ln] = true;
            }
            assert(std::popcount(remaining) + length == 13);
            std::vector<Mask> full;
            for (int ln = 0; ln < max_lines; ++ln) {
                Mask trace = table[ln];
                if (std::popcount(trace) >= 2) full.push_back(trace | (extended[ln] ? witness : 0));
            }
            for (Mask singles = remaining; singles; singles &= singles - 1) {
                const int y = std::countr_zero(singles);
                assert(singleton_count[y] > 0);
                full.push_back(witness | (Mask{1} << y));
            }
            const auto begin = std::clock();
            case_end = begin + seconds * CLOCKS_PER_SEC;
            nodes = 0;
            std::cout << key << (count_only ? " count " : " case ") << id << " ";
            try {
                Deck(std::move(full)).exclude(prep.at(key), ++counts[key] == 1, count_only);
            } catch (const Limit&) {
                std::cout << "LIMIT";
            }
            std::cout << " nodes " << nodes << " cpu "
                      << double(std::clock() - begin) / CLOCKS_PER_SEC << std::endl;
        }
        input >> std::ws;
        assert(input.eof());
    }
    return 0;
}
