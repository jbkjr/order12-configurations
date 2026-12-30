#include <algorithm>
#include <array>
#include <cassert>
#include <bit>
#include <cstdint>
#include <iostream>
#include <set>
#include <string_view>
#include <utility>
#include <vector>

#ifdef NDEBUG
#error This verifier requires assertions.
#endif

using Mask = __uint128_t;
using Bits = std::vector<std::uint64_t>;
using Point = std::array<int, 4>;

Mask bit(int index) {
    assert(index >= 0 && index < 128);
    return Mask{1} << index;
}

int weight(Mask bits) {
    return std::popcount(std::uint64_t(bits)) + std::popcount(std::uint64_t(bits >> 64));
}

int take(Mask& bits) {
    assert(bits);
    std::uint64_t low = bits;
    int index = low ? std::countr_zero(low) : 64 + std::countr_zero(std::uint64_t(bits >> 64));
    bits &= bits - 1;
    return index;
}

int base_three(Point p) {
    return p[0] + 3 * p[1] + 9 * p[2] + 27 * p[3];
}

Point coordinates(int number) {
    Point p{};
    for (auto& x : p) {
        x = number % 3;
        number /= 3;
    }
    return p;
}

int projective_rep(Point p) {
    for (int coordinate : p) {
        if (coordinate == 0) continue;
        for (auto& x : p) x = (coordinate * x) % 3;
        return base_three(p);
    }
    assert(false);
    return 0;
}

struct Geometry {
    std::vector<int> points;
    std::vector<Mask> lines;
};

Geometry projective_space(int dimension) {
    Geometry space;
    std::array<int, 81> index;
    index.fill(-1);
    for (int number = 1; number < (dimension == 3 ? 81 : 27); ++number) {
        if (projective_rep(coordinates(number)) == number) {
            index[number] = space.points.size();
            space.points.push_back(number);
        }
    }
    std::set<Mask> lines;
    for (int j = 0; j < int(space.points.size()); ++j) {
        for (int i = 0; i < j; ++i) {
            Point p = coordinates(space.points[i]);
            Point q = coordinates(space.points[j]);
            Mask line = bit(i) | bit(j);
            for (int coefficient : {1, 2}) {
                Point r{};
                for (int k = 0; k < 4; ++k) r[k] = (p[k] + coefficient * q[k]) % 3;
                line |= bit(index[projective_rep(r)]);
            }
            assert(weight(line) == 4);
            lines.insert(line);
        }
    }
    space.lines.assign(lines.begin(), lines.end());
    assert(space.points.size() == (dimension == 3 ? 40 : 13));
    assert(space.lines.size() == (dimension == 3 ? 130 : 13));
    return space;
}

Mask coordinate_line(const Geometry& space, int i, int j) {
    Mask line = 0;
    for (int p = 0; p < int(space.points.size()); ++p) {
        Point v = coordinates(space.points[p]);
        for (int k : {i, j}) v[k] = 0;
        if (v == Point{}) line |= bit(p);
    }
    assert(weight(line) == 4);
    return line;
}

struct Design {
    Mask support;
    std::vector<Mask> blocks;
    std::array<Mask, 40> incident{};
    std::vector<Mask> disjoint;
};

Design restrict(const Geometry& space, Mask removed, int order) {
    Design design{};
    design.support = ((bit(space.points.size())) - 1) & ~removed;
    std::array<Mask, 40> covered{};
    std::array<int, 5> sizes{};
    for (Mask line : space.lines) {
        Mask trace = line & design.support;
        if (!trace) continue;
        assert(weight(trace) >= 2 && weight(trace) <= 4);
        ++sizes[weight(trace)];
        int block = design.blocks.size();
        design.blocks.push_back(trace);
        for (Mask points = trace; points;) {
            int p = take(points);
            Mask others = trace ^ bit(p);
            assert(!(covered[p] & others));
            covered[p] |= others;
            design.incident[p] |= bit(block);
        }
    }
    for (Mask points = design.support; points;) {
        int p = take(points);
        assert(covered[p] == (design.support ^ bit(p)));
        assert(weight(design.incident[p]) == order + 1);
    }
    if (order == 12) {
        assert(weight(removed) == 10 && weight(design.support) == 30);
        assert((sizes == std::array<int, 5>{0, 0, 27, 64, 36}));
    }
    for (Mask block : design.blocks) {
        Mask others = bit(design.blocks.size()) - 1;
        for (Mask points = block; points;) others &= ~design.incident[take(points)];
        design.disjoint.push_back(others);
    }
    return design;
}

std::array<int, 3> choose_roots(const Design& design, int size) {
    for (int a = 0; a < int(design.blocks.size()); ++a) {
        Mask A = design.blocks[a];
        if (weight(A) != size) continue;
        for (int b = 0; b < a; ++b) {
            Mask B = design.blocks[b];
            if (weight(B) != size || !(A & B)) continue;
            for (int c = 0; c < b; ++c) {
                Mask C = design.blocks[c];
                if (weight(C) == size && (A & C) && (B & C) && !(A & B & C))
                    return {c, b, a};
            }
        }
    }
    assert(false);
    return {};
}

struct Pencil {
    std::vector<Mask> partitions;
    std::vector<std::vector<int>> resolutions;
};

void point_cover(const Design& design, Mask remaining, Mask available,
                 Mask selected, int slots, std::vector<Mask>& partitions) {
    if (!remaining) {
        partitions.push_back(selected);
        return;
    }
    if (!slots) return;
    Mask choices = available;
    int minimum = 128;
    for (Mask points = remaining; points;) {
        Mask usable = available & design.incident[take(points)];
        int count = weight(usable);
        if (!count) return;
        if (count < minimum) {
            choices = usable;
            minimum = count;
        }
    }
    while (choices) {
        int next = take(choices);
        assert((remaining & design.blocks[next]) == design.blocks[next]);
        point_cover(design, remaining ^ design.blocks[next], available & design.disjoint[next],
                    selected | bit(next), slots - 1, partitions);
    }
}

void include(Bits& bits, int index) {
    bits[index / 64] |= std::uint64_t{1} << (index % 64);
}

Bits filled(int size) {
    Bits result((size + 63) / 64, ~std::uint64_t{0});
    if (size % 64) result.back() = (std::uint64_t{1} << (size % 64)) - 1;
    return result;
}

struct ResolutionSearch {
    Pencil& pencil;
    std::vector<Bits> containing;
    std::vector<Bits> conflicts;
    std::vector<Bits> live;
    std::vector<int> chosen;
    std::uint64_t nodes{};

    ResolutionSearch(Pencil& pencil_, int blocks, int slots)
        : pencil(pencil_), containing(blocks, Bits((pencil.partitions.size() + 63) / 64)),
          conflicts(pencil.partitions.size(), containing.front()),
          live(slots + 1, containing.front()), chosen(slots) {
        for (int i = 0; i < int(pencil.partitions.size()); ++i)
            for (Mask members = pencil.partitions[i]; members;) include(containing[take(members)], i);
        for (int i = 0; i < int(pencil.partitions.size()); ++i) {
            for (Mask members = pencil.partitions[i]; members;) {
                const Bits& members_of_block = containing[take(members)];
                for (int w = 0; w < int(members_of_block.size()); ++w)
                    conflicts[i][w] |= members_of_block[w];
            }
        }
        live.front() = filled(pencil.partitions.size());
    }

    void search(Mask remaining, int depth) {
        ++nodes;
        if (depth == int(chosen.size())) {
            if (!remaining) pencil.resolutions.push_back(chosen);
            return;
        }
        if (!remaining) return;
        const Bits& available = live[depth];
        int minimum = pencil.partitions.size() + 1;
        int target = -1;
        for (Mask blocks = remaining; blocks;) {
            int block = take(blocks);
            int count = 0;
            for (int w = 0; w < int(available.size()); ++w)
                count += std::popcount(available[w] & containing[block][w]);
            if (!count) return;
            if (count < minimum) {
                minimum = count;
                target = block;
            }
        }
        assert(target >= 0);
        for (int w = 0; w < int(available.size()); ++w) {
            std::uint64_t options = available[w] & containing[target][w];
            while (options) {
                int choice = 64 * w + std::countr_zero(options);
                options &= options - 1;
                assert((remaining & pencil.partitions[choice]) == pencil.partitions[choice]);
                for (int j = 0; j < int(available.size()); ++j)
                    live[depth + 1][j] = available[j] & ~conflicts[choice][j];
                chosen[depth] = choice;
                search(remaining ^ pencil.partitions[choice], depth + 1);
            }
        }
    }
};

void check_resolutions(const Design& design, int root, int order, const Pencil& pencil) {
    for (Mask parts : pencil.partitions) {
        Mask points = design.blocks[root];
        assert(weight(parts) <= order);
        while (parts) {
            Mask block = design.blocks[take(parts)];
            assert(!(points & block));
            points |= block;
        }
        assert(points == design.support);
    }
    for (const auto& resolution : pencil.resolutions) {
        assert(int(resolution.size()) == order + 1 - weight(design.blocks[root]));
        Mask blocks = 0;
        for (int index : resolution) {
            assert(!(blocks & pencil.partitions[index]));
            blocks |= pencil.partitions[index];
        }
        assert(blocks == design.disjoint[root]);
    }
}

Pencil enumerate(const Design& design, int root, int order) {
    Pencil pencil;
    point_cover(design, design.support ^ design.blocks[root], design.disjoint[root],
                0, order, pencil.partitions);
    ResolutionSearch search(pencil, design.blocks.size(), order + 1 - weight(design.blocks[root]));
    search.search(design.disjoint[root], 0);
    check_resolutions(design, root, order, pencil);
    std::cout << "root " << root << " trace " << std::uint64_t(design.blocks[root])
              << " partitions " << pencil.partitions.size()
              << " resolutions " << pencil.resolutions.size() << " nodes " << search.nodes
              << std::endl;
    return pencil;
}

using Graph = std::vector<std::vector<int>>;

bool compatible(const Pencil& a, const std::vector<int>& x, const Pencil& b,
                const std::vector<int>& y) {
    for (int i : x)
        for (int j : y)
            if (weight(a.partitions[i] & b.partitions[j]) > 1) return false;
    return true;
}

Graph edges(const Pencil& a, const Pencil& b, bool exhaustive_control) {
    int n = b.resolutions.size();
    Bits all = filled(n);
    std::vector<Bits> using_partition(b.partitions.size(), Bits(all.size()));
    for (int j = 0; j < n; ++j)
        for (int part : b.resolutions[j]) include(using_partition[part], j);

    std::vector<Bits> eligible(a.partitions.size(), all);
    for (int i = 0; i < int(a.partitions.size()); ++i) {
        for (int j = 0; j < int(b.partitions.size()); ++j) {
            if (weight(a.partitions[i] & b.partitions[j]) <= 1) continue;
            for (int w = 0; w < int(all.size()); ++w)
                eligible[i][w] &= ~using_partition[j][w];
        }
    }
    Graph out(a.resolutions.size());
    std::uint64_t count = 0;
    for (int i = 0; i < int(a.resolutions.size()); ++i) {
        const auto& x = a.resolutions[i];
        for (int w = 0; w < int(all.size()); ++w) {
            std::uint64_t choices = all[w];
            for (int part : x) {
                choices &= eligible[part][w];
                if (!choices) break;
            }
            while (choices) {
                int j = 64 * w + std::countr_zero(choices);
                choices &= choices - 1;
                assert(j < n && compatible(a, x, b, b.resolutions[j]));
                out[i].push_back(j);
                ++count;
            }
        }
        if (exhaustive_control) {
            for (int j = 0; j < n; ++j) {
                assert(std::binary_search(out[i].begin(), out[i].end(), j)
                       == compatible(a, x, b, b.resolutions[j]));
            }
        }
    }
    std::cout << "edges " << count << std::endl;
    return out;
}

std::uint64_t triangles(const Graph& ab, const Graph& ac, const Graph& bc) {
    std::uint64_t count = 0;
    for (int i = 0; i < int(ab.size()); ++i) {
        for (int j : ab[i]) {
            const auto& x = ac[i];
            const auto& y = bc[j];
            for (auto p = x.begin(), q = y.begin(); p != x.end() && q != y.end();) {
                if (*p < *q) ++p;
                else if (*q < *p) ++q;
                else {
                    ++count;
                    ++p;
                    ++q;
                }
            }
        }
    }
    return count;
}

void join_control() {
    // A resolution picks a perfect matching independently on four groups of
    // four block IDs. It is compatible with another iff all four choices differ.
    Pencil pencil;
    for (int group = 0; group < 4; ++group)
        for (int pair : {3, 12, 5, 10, 9, 6}) pencil.partitions.push_back(Mask(pair) << (4 * group));
    for (int code = 0; code < 81; ++code) {
        int remaining = code;
        std::vector<int> resolution;
        for (int group = 0; group < 4; ++group) {
            int first = 6 * group + 2 * (remaining % 3);
            remaining /= 3;
            resolution.push_back(first);
            resolution.push_back(first + 1);
        }
        pencil.resolutions.push_back(resolution);
    }
    std::cout << "control with 81 resolutions across two bitset words" << std::endl;
    const Graph graph = edges(pencil, pencil, true);
    for (const auto& row : graph) assert(row.size() == 16);
    auto count = triangles(graph, graph, graph);
    assert(count == 1296);
    std::cout << "triangles " << count << std::endl;
}

void verify(std::string_view name, const Design& design, int order, int root_size, bool control) {
    std::cout << name << std::endl;
    auto roots = choose_roots(design, root_size);
    auto a = enumerate(design, roots[0], order);
    auto b = enumerate(design, roots[1], order);
    auto c = enumerate(design, roots[2], order);
    auto ab = edges(a, b, control);
    auto ac = edges(a, c, control);
    auto bc = edges(b, c, control);
    auto count = triangles(ab, ac, bc);
    assert(control ? count > 0 : count == 0);
    std::cout << "triangles " << count << std::endl;
}

#ifndef TWO30_LIBRARY
int main() {
    const Graph different{{1}, {0}};
    assert(triangles(different, different, different) == 0);
    const Graph all_but_diagonal{{1, 2}, {0, 2}, {0, 1}};
    assert(triangles(all_but_diagonal, all_but_diagonal, all_but_diagonal) == 6);
    join_control();

    auto plane = projective_space(2);
    auto origin = std::find(plane.points.begin(), plane.points.end(), base_three({0, 0, 1, 0}));
    assert(origin != plane.points.end());
    Mask removed = coordinate_line(plane, 0, 1) | bit(origin - plane.points.begin());
    verify("control PG(2,3) minus a line and one affine point", restrict(plane, removed, 3),
           3, 3, true);

    auto space = projective_space(3);
    Mask e01 = coordinate_line(space, 0, 1);
    verify("coordinate star", restrict(space, e01 | coordinate_line(space, 0, 2)
        | coordinate_line(space, 0, 3), 12), 12, 4, false);
    verify("coordinate path", restrict(space, e01 | coordinate_line(space, 1, 2)
        | coordinate_line(space, 2, 3), 12), 12, 4, false);
}
#endif
