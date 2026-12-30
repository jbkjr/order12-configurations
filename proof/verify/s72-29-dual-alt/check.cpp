#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <set>
#include <vector>

using Mask = std::uint64_t;
using Price = std::int64_t;
using Point = std::array<int, 4>;

constexpr int points = 40;
constexpr int lines = 130;
constexpr int deleted_points = 11;
constexpr int parts_limit = 13;
constexpr Mask all_points = (Mask{1} << points) - 1;
constexpr Price infinity = std::numeric_limits<Price>::max();

Mask bit(int point) { return Mask{1} << point; }

std::vector<Mask> projective_lines() {
    std::vector<Point> vectors;
    for (int a = 0; a < 3; ++a)
        for (int b = 0; b < 3; ++b)
            for (int c = 0; c < 3; ++c)
                for (int d = 0; d < 3; ++d) {
                    Point point{a,b,c,d};
                    auto leading = std::find_if(point.begin(), point.end(), [](int x) { return x; });
                    if (leading != point.end() && *leading == 1)
                        vectors.push_back(point);
                }
    assert(vectors.size() == points);
    auto index = [&vectors](Point point) {
        auto leading = std::find_if(point.begin(), point.end(), [](int x) { return x; });
        assert(leading != point.end());
        if (*leading == 2)
            for (int &coordinate : point)
                coordinate = 2 * coordinate % 3;
        auto found = std::lower_bound(vectors.begin(), vectors.end(), point);
        assert(found != vectors.end() && *found == point);
        return static_cast<int>(found - vectors.begin());
    };
    std::set<Mask> masks;
    for (int i = 0; i < points; ++i)
        for (int j = i + 1; j < points; ++j) {
            Point sum{}, difference{};
            for (int coord = 0; coord < 4; ++coord) {
                sum[coord] = (vectors[i][coord] + vectors[j][coord]) % 3;
                difference[coord] = (vectors[i][coord] + 3 - vectors[j][coord]) % 3;
            }
            auto line = bit(i) | bit(j) | bit(index(sum)) | bit(index(difference));
            assert(std::popcount(line) == 4);
            masks.insert(line);
        }
    assert(masks.size() == lines);
    std::vector<Mask> ordered(masks.begin(), masks.end());
    for (int i = 0; i < points; ++i) {
        assert(std::count_if(ordered.begin(), ordered.end(),
               [i](Mask line) { return (line & bit(i)) != 0; }) == 13);
        for (int j = i + 1; j < points; ++j) {
            Mask pair = bit(i) | bit(j);
            assert(std::count_if(ordered.begin(), ordered.end(),
                   [pair](Mask line) { return (line & pair) == pair; }) == 1);
        }
    }
    return ordered;
}

struct Result {
    std::uint64_t count = 0;
    std::uint64_t have_singletons = 0;
};

struct Partition {
    std::array<int, parts_limit> selected{};
    int size;
    int restoration;
    bool singleton;
};

class Checker {
public:
    Checker(Mask deleted, const std::vector<Mask> &full_lines)
        : visible(all_points ^ deleted) {
        assert((deleted & ~all_points) == 0 && std::popcount(deleted) == deleted_points);
        int next_deleted = 0;
        std::array<int, points> degrees{};
        for (int x = 0; x < points; ++x)
            if (deleted & bit(x))
                deleted_index[x] = next_deleted++;
        for (int id = 0; id < lines; ++id) {
            Mask full = full_lines[id];
            Mask trace = full & visible;
            traces[id] = trace;
            auto size = std::popcount(trace);
            ++trace_sizes[size];
            for (int x = 0; x < points; ++x)
                if ((deleted & bit(x)) && (full & bit(x))) {
                    int idx = deleted_index[x];
                    if (size == 0)
                        ++empty[idx];
                    else if (size == 1)
                        singleton_through[std::countr_zero(trace)].push_back(idx);
                    else
                        deleted_on_line[id].push_back(idx);
                }
            if (size >= 2)
                for (Mask rem = trace; rem; rem &= rem - 1) {
                    int p = std::countr_zero(rem);
                    options[p].push_back(id);
                    ++degrees[p];
                }
        }
        for (int x = 0; x < points; ++x)
            if ((visible & bit(x)) && degrees[x] < 13)
                singleton_allowed[x] = true;
    }

    void read_prices() {
        int count;
        std::cin >> count;
        assert(std::cin && count >= 1 && count < 10000);
        std::set<std::pair<int, int>> seen;
        prices = {};
        constant = 0;
        for (int n = 0; n < count; ++n) {
            int i, j;
            Price price;
            std::cin >> i >> j >> price;
            assert(std::cin && -1000000000000LL <= price && price <= 1000000000000LL);
            assert(seen.emplace(i, j).second);
            if (i == -1 && j == -1) {
                constant = price;
                continue;
            }
            assert(i >= 0 && i <= j && j < lines);
            assert(std::popcount(traces[i]) >= 2 && std::popcount(traces[j]) >= 2);
            if (i < j) assert((traces[i] & traces[j]) == 0);
            prices[i][j] = price;
            prices[j][i] = price;
        }
        assert(seen.contains({-1, -1}));
    }

    void check(int limit, int steps) {
        assert(0 <= limit && limit < 13 && 0 < steps && steps <= 1000);
        visit(visible, 0, 0, false);
        std::cout << "trace sizes 0..4";
        for (auto n : trace_sizes) std::cout << " " << n;
        std::cout << "\nrestoration maximum: partitions / with singleton\n";
        for (int max = 0; max <= parts_limit; ++max) {
            auto [count, have_singletons] = results[max];
            if (count > 0) std::cout << max << ": " << count << " / " << have_singletons << "\n";
        }
        auto active = partitions;
        std::erase_if(active, [limit](const Partition &p) { return p.restoration > limit; });
        std::cout << "limit " << limit << ", partitions " << active.size()
                  << ", with singleton " << std::count_if(active.begin(), active.end(),
                     [](const Partition &p) { return p.singleton; })
                  << ", nodes " << nodes << "\n";
        assert(!active.empty());
        for (int step = 1; step <= steps; ++step) {
            read_prices();
            auto target = target_price();
            Price minimum = infinity;
            std::size_t equal = 0;
            std::vector<Partition> remaining;
            remaining.reserve(active.size());
            for (const Partition &p : active) {
                auto cost = charge(p);
                minimum = std::min(minimum, cost);
                equal += cost == target;
                if (cost <= target) remaining.push_back(p);
            }
            std::cout << "step " << step << ", tested " << active.size()
                      << ", removed " << active.size() - remaining.size()
                      << ", equal " << equal << ", minimum " << minimum
                      << ", target " << target << "\n";
            assert(!active.empty() && minimum >= 0);
            if (step < steps) {
                assert(target >= 0);
                active.swap(remaining);
            } else {
                assert(target < 0);
                if (steps > 1 || limit < 11) {
                    Price base_min = infinity;
                    for (const Partition &p : partitions)
                        if (p.restoration <= 11)
                            base_min = std::min(base_min, charge(p));
                    std::cout << "final-vector control, minimum without earlier restrictions "
                              << base_min << "\n";
                    assert(base_min < 0);
                } else {
                    Price restoring_min = infinity;
                    for (const Partition &p : partitions)
                        if (p.restoration >= 12)
                            restoring_min = std::min(restoring_min, charge(p));
                    std::cout << "restoration control, min charge over restorable pencils "
                              << restoring_min << "\n";
                    assert(restoring_min < 0);
                }
            }
        }
    }

private:
    const Mask visible;
    std::array<int, points> deleted_index{};
    std::array<Mask, lines> traces{};
    std::array<int, 5> trace_sizes{};
    std::array<std::vector<int>, points> options;
    std::array<bool, points> singleton_allowed{};
    std::array<std::vector<int>, points> singleton_through;
    std::array<std::vector<int>, lines> deleted_on_line;
    std::array<int, deleted_points> empty{}, through{};
    std::array<std::array<Price, lines>, lines> prices{};
    std::array<int, parts_limit> selected{};
    std::array<Result, parts_limit + 1> results{};
    Price constant = 0;
    std::uint64_t nodes = 0;

    std::vector<Partition> partitions;

    Price target_price() const {
        Price target = 128 * constant;
        for (int i = 0; i < lines; ++i) {
            int size = std::popcount(traces[i]);
            if (size < 2) continue;
            target += (13 - size) * prices[i][i];
            for (int j = i + 1; j < lines; ++j)
                if (std::popcount(traces[j]) >= 2 && (traces[i] & traces[j]) == 0)
                    target += prices[i][j];
        }
        return target;
    }

    Price charge(const Partition &p) const {
        Price value = constant;
        for (int i = 0; i < p.size; ++i) {
            auto id = p.selected[i];
            value += prices[id][id];
            for (int j = 0; j < i; ++j)
                value += prices[id][p.selected[j]];
        }
        return value;
    }

    void visit(Mask uncovered, int parts, int size, bool seen_singleton) {
        ++nodes;
        if (!uncovered) {
            int max = 0;
            for (int x = 0; x < deleted_points; ++x)
                max = std::max(max, through[x] + std::min(parts_limit - parts, empty[x]));
            assert(max <= parts_limit);
            auto &result = results[max];
            ++result.count;
            result.have_singletons += seen_singleton;
            partitions.push_back({selected, size, max, seen_singleton});
            return;
        }
        if (std::popcount(uncovered) > 4 * (parts_limit - parts))
            return;
        int pivot = std::countr_zero(uncovered);
        if (singleton_allowed[pivot]) {
            for (int x : singleton_through[pivot]) ++through[x];
            visit(uncovered ^ bit(pivot), parts + 1, size, true);
            for (int x : singleton_through[pivot]) --through[x];
        }
        for (int id : options[pivot]) {
            Mask trace = traces[id];
            if ((trace & uncovered) != trace)
                continue;
            selected[size] = id;
            for (int x : deleted_on_line[id]) ++through[x];
            visit(uncovered ^ trace, parts + 1, size + 1, seen_singleton);
            for (int x : deleted_on_line[id]) --through[x];
        }
    }

};

int main() {
    auto geometry = projective_lines();
    int cases;
    std::cin >> cases;
    assert(std::cin && cases > 0);
    for (int n = 0; n < cases; ++n) {
        Mask deleted;
        int cutoff, steps;
        std::cin >> deleted >> cutoff >> steps;
        assert(std::cin);
        std::cout << "deleted mask " << deleted << "\n";
        Checker checker(deleted, geometry);
        checker.check(cutoff, steps);
    }
}
