#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <cstdint>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

constexpr int point_count = 27;
constexpr int line_count = 117;
constexpr int inside_count = 36;
constexpr int any_points = (1 << point_count) - 1;
using LineSet = std::bitset<line_count>;
using Class = std::array<int, 9>;
using Permutation = std::array<int, 4>;
using Alignment = std::array<Permutation, 3>;

void require(bool good, const char* message) {
    if (!good) {
        throw std::runtime_error(message);
    }
}

int add2(int a, int b) {
    return ((a / 3 + b / 3) % 3) * 3 + (a % 3 + b % 3) % 3;
}

int twice2(int a) { return add2(a, a); }

constexpr std::array<int, 4> direction_vectors{1, 3, 4, 5};

struct Geometry {
    std::array<int, line_count> points{};
    std::map<int, int> index;
    std::array<LineSet, line_count> disjoint{};
    std::vector<Class> mixed;
    std::vector<Class> transversal_only;

    Geometry() {
        for (int layer = 0; layer < 3; ++layer) {
            for (int direction = 0; direction < 4; ++direction) {
                const int vector = direction_vectors[direction];
                std::set<int> lines;
                for (int a = 0; a < 9; ++a) {
                    lines.insert((1 << a) | (1 << add2(a, vector)) |
                                 (1 << add2(a, twice2(vector))));
                }
                require(lines.size() == 3, "three parallel lines per direction");
                std::copy(lines.begin(), lines.end(), points.begin() + layer * 12 + direction * 3);
            }
            for (int line = 12 * layer; line < 12 * (layer + 1); ++line) {
                points[line] <<= 9 * layer;
            }
        }
        for (int a = 0; a < 9; ++a) {
            for (int b = 0; b < 9; ++b) {
                const int c = twice2(add2(a, b));
                points[36 + 9 * a + b] = (1 << a) | (1 << (9 + b)) | (1 << (18 + c));
            }
        }
        for (int line = 0; line < line_count; ++line) {
            require(std::popcount(static_cast<unsigned>(points[line])) == 3, "line size");
            require(index.emplace(points[line], line).second, "duplicate line");
            for (int other = 0; other < line_count; ++other) {
                disjoint[line].set(other, (points[line] & points[other]) == 0);
            }
            require(disjoint[line].count() == 80, "disjoint lines per root");
        }
        for (int a = 0; a < point_count; ++a) {
            for (int b = a + 1; b < point_count; ++b) {
                int count = 0;
                for (int line : points) {
                    int pair = (1 << a) | (1 << b);
                    count += (line & pair) == pair;
                }
                require(count == 1, "point pair must define a unique line");
            }
        }
        Class row{};
        match(any_points, row, 0, transversal_only);
        for (int a = 0; a < 12; ++a) {
            for (int b = 12; b < 24; ++b) {
                for (int c = 24; c < 36; ++c) {
                    row[0] = a;
                    row[1] = b;
                    row[2] = c;
                    match(any_points ^ points[a] ^ points[b] ^ points[c], row, 3, mixed);
                }
            }
        }
        for (const auto* inventory : {&mixed, &transversal_only}) {
            require(std::set<Class>(inventory->begin(), inventory->end()).size() == inventory->size(),
                    "duplicate generated class");
            for (const Class& cls : *inventory) {
                int seen = 0;
                for (int l : cls) {
                    require((seen & points[l]) == 0, "class overlap");
                    seen |= points[l];
                }
                require(seen == any_points, "class does not cover all points");
            }
        }
    }

    void match(int left, Class& row, int size, std::vector<Class>& inventory) const {
        if (size == 9) {
            require(left == 0, "unfinished layer");
            inventory.push_back(row);
            return;
        }
        const int a = std::countr_zero(static_cast<unsigned>(left));
        require(a < 9, "missing pivot in layer zero");
        for (int b = 0; b < 9; ++b) {
            const int line = 36 + 9 * a + b;
            if ((points[line] & left) == points[line]) {
                row[size] = line;
                match(left ^ points[line], row, size + 1, inventory);
            }
        }
    }
};

std::array<LineSet, 4> specials(const Alignment& alignment) {
    std::array<LineSet, 4> result{};
    for (int label = 0; label < 4; ++label) {
        for (int layer = 0; layer < 3; ++layer) {
            for (int offset = 0; offset < 3; ++offset) {
                result[label].set(12 * layer + 3 * alignment[layer][label] + offset);
            }
        }
    }
    return result;
}

struct Action {
    Permutation directions{};
    std::array<int, 3> layers{};
    std::array<int, line_count> lines{};
};

std::vector<Action> actions(const Geometry& g) {
    std::vector<Action> result;
    for (int i = 1; i < 9; ++i) {
        for (int j = 1; j < 9; ++j) {
            if (i == j || twice2(i) == j) {
                continue;
            }
            std::array<int, 9> point_map{};
            for (int u = 0; u < 3; ++u) {
                for (int v = 0; v < 3; ++v) {
                    int a = u == 0 ? 0 : (u == 1 ? i : twice2(i));
                    int b = v == 0 ? 0 : (v == 1 ? j : twice2(j));
                    point_map[3 * u + v] = add2(a, b);
                }
            }
            Permutation direction_map{};
            for (int dir = 0; dir < 4; ++dir) {
                int image = point_map[direction_vectors[dir]];
                auto it = std::find(direction_vectors.begin(), direction_vectors.end(),
                                    std::min(image, twice2(image)));
                require(it != direction_vectors.end(), "mapped direction");
                direction_map[dir] = static_cast<int>(it - direction_vectors.begin());
            }
            std::array<int, 3> layer_map{0, 1, 2};
            do {
                Action action{direction_map, layer_map, {}};
                LineSet images;
                for (int line = 0; line < line_count; ++line) {
                    int mapped = 0;
                    for (int p = 0; p < point_count; ++p) {
                        if ((g.points[line] & (1 << p)) != 0) {
                            mapped |= 1 << (9 * layer_map[p / 9] + point_map[p % 9]);
                        }
                    }
                    const int image = g.index.at(mapped);
                    require(!images.test(image), "line action is not injective");
                    images.set(image);
                    action.lines[line] = image;
                }
                result.push_back(action);
            } while (std::next_permutation(layer_map.begin(), layer_map.end()));
        }
    }
    require(result.size() == 288, "48 linear maps and six layer maps");
    return result;
}

std::map<Alignment, std::set<Alignment>> alignments(const std::vector<Action>& maps) {
    constexpr Permutation identity{0, 1, 2, 3};
    std::set<Alignment> assigned;
    std::map<Alignment, std::set<Alignment>> result;
    Permutation second = identity;
    do {
        Permutation third = identity;
        do {
            const Alignment source{identity, second, third};
            if (assigned.contains(source)) {
                continue;
            }
            const auto input = specials(source);
            std::set<Alignment> orbit;
            for (const auto& action : maps) {
                Alignment image{};
                for (int label = 0; label < 4; ++label) {
                    std::array<int, 3> directions{};
                    for (int layer = 0; layer < 3; ++layer) {
                        directions[action.layers[layer]] = action.directions[source[layer][label]];
                    }
                    for (int layer = 0; layer < 3; ++layer) {
                        image[layer][directions[0]] = directions[layer];
                    }
                }
                auto target = specials(image);
                for (const LineSet& cls : input) {
                    LineSet mapped;
                    for (int l = 0; l < line_count; ++l) {
                        if (cls.test(l)) {
                            mapped.set(action.lines[l]);
                        }
                    }
                    require(std::find(target.begin(), target.end(), mapped) != target.end(),
                            "layer-direction action does not map full special class");
                }
                orbit.insert(image);
            }
            require(orbit.contains(source), "orbit lacks identity");
            for (const auto& image : orbit) {
                require(assigned.insert(image).second, "overlapping alignment orbits");
            }
            result.emplace(source, std::move(orbit));
        } while (std::next_permutation(third.begin(), third.end()));
    } while (std::next_permutation(second.begin(), second.end()));
    require(assigned.size() == 24 * 24, "alignment coverage");
    return result;
}

std::array<int, inside_count> label_map(const Alignment& alignment) {
    std::array<int, inside_count> result{};
    for (int layer = 0; layer < 3; ++layer) {
        for (int label = 0; label < 4; ++label) {
            int first = 12 * layer + 3 * alignment[layer][label];
            std::fill_n(result.begin() + first, 3, label);
        }
    }
    return result;
}

bool eligible(const Class& cls, const std::array<int, inside_count>& labels) {
    return labels[cls[0]] != labels[cls[1]] && labels[cls[1]] != labels[cls[2]] &&
           labels[cls[0]] != labels[cls[2]];
}

int direction(int line) {
    if (line < inside_count) {
        return (line % 12) / 3;
    }
    int a = (line - inside_count) / 9;
    int b = (line - inside_count) % 9;
    return 4 + add2(b, twice2(a));
}

bool distinct_directions(const Class& cls) {
    unsigned used = 0;
    for (int l : cls) {
        used |= 1U << direction(l);
    }
    return std::popcount(used) == 9;
}

using Resolution = std::array<int, 9>;

struct RootSearch {
    struct Entry {
        int global_id;
        LineSet lines;
    };
    std::vector<Entry> entries;
    std::array<std::vector<int>, line_count> containing;
    Resolution chosen{};
    LineSet partners;
    std::vector<Resolution> solutions;
    std::uint64_t nodes = 0;
    std::uint64_t limit = 0;
    bool capped = false;

    bool walk(const LineSet& left, int depth, std::size_t max_solutions,
              const std::vector<bool>* forbidden = nullptr) {
        if (++nodes > limit) {
            capped = true;
            return true;
        }
        if (left.none()) {
            require(depth == 9, "wrong number of classes at root");
            Resolution copy = chosen;
            std::sort(copy.begin(), copy.end());
            solutions.push_back(copy);
            return solutions.size() == max_solutions;
        }
        std::size_t minimum = entries.size() + 1;
        int pivot = -1;
        for (int line = 0; line < line_count; ++line) {
            if (!left.test(line)) {
                continue;
            }
            std::size_t count = 0;
            for (int option : containing[line]) {
                if (forbidden != nullptr && (*forbidden)[option]) {
                    continue;
                }
                const LineSet& partners = entries[option].lines;
                if ((left & partners) == partners && ++count == minimum) {
                    break;
                }
            }
            if (count == 0) {
                return false;
            }
            if (count < minimum) {
                pivot = line;
                minimum = count;
                if (minimum == 1) {
                    break;
                }
            }
        }
        require(pivot >= 0 && depth < 9, "invalid local search pivot");
        for (int option : containing[pivot]) {
            if (forbidden != nullptr && (*forbidden)[option]) {
                continue;
            }
            const Entry& entry = entries[option];
            if ((left & entry.lines) == entry.lines) {
                chosen[depth] = entry.global_id;
                if (walk(left ^ entry.lines, depth + 1, max_solutions, forbidden)) {
                    return true;
                }
            }
        }
        return false;
    }

    RootSearch(const Geometry& g, int root, const std::array<int, inside_count>& labels,
               const std::array<LineSet, 4>& fixed, std::uint64_t node_limit,
               std::size_t max_solutions, bool parallel = false) : limit(node_limit) {
        partners = g.disjoint[root] & ~fixed[labels[root]];
        require(partners.count() == 72, "unclaimed root partners");
        for (int id = 0; id < static_cast<int>(g.mixed.size()); ++id) {
            const Class& cls = g.mixed[id];
            if (std::find(cls.begin(), cls.begin() + 3, root) == cls.begin() + 3 ||
                !eligible(cls, labels) || (parallel && !distinct_directions(cls))) {
                continue;
            }
            LineSet lines;
            const int option = static_cast<int>(entries.size());
            for (int l : cls) {
                if (l != root) {
                    require(partners.test(l), "root candidate already claimed or intersecting");
                    containing[l].push_back(option);
                    lines.set(l);
                }
            }
            entries.push_back({id, lines});
        }
        if (max_solutions == 0) {
            return;
        }
        walk(partners, 0, max_solutions);
        validate(g, root);
    }

    void validate(const Geometry& g, int root) const {
        for (const Resolution& solution : solutions) {
            LineSet covered;
            for (int id : solution) {
                for (int l : g.mixed[id]) {
                    if (l != root) {
                        require(!covered.test(l), "root witness repeats a partner");
                        covered.set(l);
                    }
                }
            }
            require(covered == partners, "root witness misses a required partner");
        }
    }
};

std::vector<LineSet> class_lines(const Geometry& geometry) {
    std::vector<LineSet> result;
    for (const Class& cls : geometry.mixed) {
        LineSet bits;
        for (int l : cls) {
            bits.set(l);
        }
        result.push_back(bits);
    }
    return result;
}

using Neighbors = std::vector<std::vector<int>>;

Neighbors compatible_solutions(const std::vector<LineSet>& classes,
                               int a, const RootSearch& left,
                               int b, const RootSearch& right) {
    require(!left.capped && !right.capped, "compatibility requires exhaustive resolutions");
    constexpr int capacity = 2048;
    using OptionSet = std::bitset<capacity>;
    require(right.entries.size() <= capacity, "compatibility bitset capacity");
    std::vector<OptionSet> incompatibility(classes.size());
    for (const auto& u : left.entries) {
        for (std::size_t j = 0; j < right.entries.size(); ++j) {
            const int v = right.entries[j].global_id;
            require(u.global_id != v, "intersecting roots cannot share a class");
            if ((classes[u.global_id] & classes[v]).count() > 1) {
                incompatibility[u.global_id].set(j);
            }
        }
    }

    std::vector<int> local_id(classes.size(), -1);
    for (int i = 0; i < static_cast<int>(right.entries.size()); ++i) {
        local_id[right.entries[i].global_id] = i;
    }
    std::vector<Resolution> right_rows;
    std::vector<std::vector<int>> using_option(right.entries.size());
    for (const Resolution& solution : right.solutions) {
        Resolution local{};
        const int id = static_cast<int>(right_rows.size());
        for (int j = 0; j < 9; ++j) {
            local[j] = local_id[solution[j]];
            require(local[j] >= 0, "right row is not in menu");
            using_option[local[j]].push_back(id);
        }
        right_rows.push_back(local);
    }

    Neighbors result;
    for (const Resolution& solution : left.solutions) {
        OptionSet forbidden;
        for (int id : solution) {
            forbidden |= incompatibility[id];
        }
        result.emplace_back();
        int pivot = -1;
        std::size_t best = right.solutions.size() + 1;
        for (int l = 0; l < line_count; ++l) {
            if (right.containing[l].empty()) {
                continue;
            }
            std::size_t count = 0;
            for (int option : right.containing[l]) {
                if (!forbidden.test(option)) {
                    count += using_option[option].size();
                    if (count >= best) {
                        break;
                    }
                }
            }
            if (count < best) {
                best = count;
                pivot = l;
                if (best == 0) {
                    break;
                }
            }
        }
        require(pivot >= 0, "missing compatibility pivot");
        if (best == 0) {
            continue;
        }
        for (int option : right.containing[pivot]) {
            if (forbidden.test(option)) {
                continue;
            }
            for (int partner : using_option[option]) {
                if (std::none_of(right_rows[partner].begin(), right_rows[partner].end(),
                                 [&](int row) { return forbidden.test(row); })) {
                    result.back().push_back(partner);
                    for (int l : solution) {
                        for (int r : right.solutions[partner]) {
                            require((classes[l] & classes[r]).count() <= 1,
                                    "compatibility witness repeats a pair");
                        }
                    }
                }
            }
        }
        auto& compatible = result.back();
        std::sort(compatible.begin(), compatible.end());
        require(std::adjacent_find(compatible.begin(), compatible.end()) == compatible.end(),
                "duplicate compatibility relation");
    }

    std::size_t total = 0;
    for (const auto& neighbors : result) {
        total += neighbors.size();
    }
    std::cout << "aligned root_pair=" << a << ',' << b << " compatible=" << total << std::endl;
    return result;
}

void aligned_check(const Geometry& geometry, const Alignment& alignment) {
    const auto labels = label_map(alignment);
    const auto fixed = specials(alignment);
    std::array<int, 3> roots{};
    for (int d = 0; d < 3; ++d) {
        for (int l = 3 * d; l < 3 * (d + 1); ++l) {
            if ((geometry.points[l] & 1) != 0) {
                roots[d] = l;
            }
        }
    }
    for (int i = 0; i < 3; ++i) {
        for (int j = i + 1; j < 3; ++j) {
            require(roots[i] != roots[j] &&
                    (geometry.points[roots[i]] & geometry.points[roots[j]]) != 0,
                    "need distinct intersecting roots");
        }
    }
    int eligible_classes = 0;
    for (const Class& cls : geometry.mixed) {
        eligible_classes += eligible(cls, labels) && distinct_directions(cls);
    }
    std::cout << "aligned mixed_classes=" << eligible_classes << std::endl;
    std::vector<RootSearch> resolved;
    for (int root : roots) {
        resolved.emplace_back(geometry, root, labels, fixed,
                              15'000'000, 10'000'000, true);
        const RootSearch& local = resolved.back();
        require(!local.capped && local.solutions.size() < 10'000'000,
                "exhaustive aligned root search hit a limit");
        std::cout << "aligned root=" << root << " candidates=" << local.entries.size()
                  << " resolutions=" << local.solutions.size() << " nodes=" << local.nodes
                  << std::endl;
    }
    const auto classes = class_lines(geometry);
    const auto ab = compatible_solutions(classes, roots[0], resolved[0], roots[1], resolved[1]);
    const auto ac = compatible_solutions(classes, roots[0], resolved[0], roots[2], resolved[2]);
    const auto bc = compatible_solutions(classes, roots[1], resolved[1], roots[2], resolved[2]);
    std::size_t triangles = 0;
    for (std::size_t a = 0; a < ab.size(); ++a) {
        for (int b : ab[a]) {
            for (int c : ac[a]) {
                triangles += std::binary_search(bc[b].begin(), bc[b].end(), c);
            }
        }
    }
    std::cout << "aligned compatibility_triangles=" << triangles << std::endl;
    require(triangles == 0, "aligned triangle still survives");
}

std::string name(const Alignment& alignment) {
    std::string result;
    for (int layer = 1; layer < 3; ++layer) {
        if (layer == 2) {
            result.push_back('/');
        }
        for (int d : alignment[layer]) {
            result.push_back(static_cast<char>('0' + d));
        }
    }
    return result;
}

bool nonuniform_roots(const Geometry& geometry, const Alignment& alignment, std::size_t orbit) {
    const auto labels = label_map(alignment);
    const auto fixed = specials(alignment);
    const auto classes = class_lines(geometry);
    std::vector<RootSearch> menus;
    std::vector<int> order;
    for (int i = 0; i < inside_count; ++i) {
        order.push_back(i);
        menus.emplace_back(geometry, i, labels, fixed, 200'000, 0);
    }
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        return menus[a].entries.size() < menus[b].entries.size();
    });
    const int root = order.front();
    RootSearch& first = menus[root];
    first.limit = 2'000'000;
    first.walk(first.partners, 0, 50'000);
    first.validate(geometry, root);
    if (first.capped || first.solutions.size() == 50'000) {
        std::cout << name(alignment) << " orbit=" << orbit << " root_limit=" << root << std::endl;
        return false;
    }

    std::vector<Resolution> retained = first.solutions;
    std::uint64_t nodes = first.nodes;
    std::cout << name(alignment) << " orbit=" << orbit << " first_root=" << root
              << " first_menu=" << first.entries.size()
              << " resolutions=" << retained.size();
    int last = root;
    unsigned limits = 0;
    for (int second : order) {
        if (second == root || retained.empty()) {
            continue;
        }
        RootSearch& next = menus[second];
        std::vector<std::vector<int>> conflicts(classes.size());
        for (const auto& candidate : first.entries) {
            const int id = candidate.global_id;
            for (int option = 0; option < static_cast<int>(next.entries.size()); ++option) {
                const int other = next.entries[option].global_id;
                if (id != other && (classes[id] & classes[other]).count() > 1) {
                    conflicts[id].push_back(option);
                }
            }
        }
        std::vector<Resolution> pass;
        for (const Resolution& source : retained) {
            std::vector<bool> forbidden(next.entries.size());
            for (int id : source) {
                for (int option : conflicts[id]) {
                    forbidden[option] = true;
                }
            }
            next.nodes = 0;
            next.capped = false;
            next.solutions.clear();
            next.walk(next.partners, 0, 1, &forbidden);
            limits += next.capped;
            nodes += next.nodes;
            if (next.capped || !next.solutions.empty()) {
                pass.push_back(source);
            }
            if (!next.solutions.empty()) {
                next.validate(geometry, second);
                for (int a : source) {
                    for (int b : next.solutions.front()) {
                        require(a == b || (classes[a] & classes[b]).count() <= 1,
                                "nonuniform compatibility witness conflicts");
                    }
                }
            }
        }
        last = second;
        std::cout << " after_" << second << '=' << pass.size();
        retained = std::move(pass);
    }
    std::cout << " last=" << last << " nodes=" << nodes << " capped_local_checks=" << limits
              << " verdict=" << (retained.empty() ? "excluded" : "unresolved") << std::endl;
    return retained.empty();
}

int main(int argc, char** argv) {
    const Geometry geometry;
    const auto cases = alignments(actions(geometry));
    std::cout << "geometry lines=" << line_count << " mixed_classes=" << geometry.mixed.size()
              << " pure_transversal_classes=" << geometry.transversal_only.size()
              << " alignment_orbits=" << cases.size() << '\n';
    constexpr Permutation identity{0, 1, 2, 3};
    constexpr Alignment uniform{identity, identity, identity};
    require(cases.begin()->first == uniform && cases.at(uniform).size() == 1,
            "fully aligned orbit");

    require(argc <= 2, "usage: check [aligned|compatible]");
    if (argc == 2 && std::string(argv[1]) == "aligned") {
        aligned_check(geometry, uniform);
        return 0;
    }
    require(argc == 1 || std::string(argv[1]) == "compatible",
            "usage: check [aligned|compatible]");
    int covered = 0;
    for (const auto& [alignment, orbit] : cases) {
        if (alignment != uniform && nonuniform_roots(geometry, alignment, orbit.size())) {
            covered += orbit.size();
        }
    }
    std::cout << "nonuniform_excluded=" << covered << " remaining=" << 575 - covered << std::endl;
    require(covered == 575, "some nonuniform alignments remain open");
    if (argc == 1) {
        aligned_check(geometry, uniform);
        std::cout << "PASS all 576 alignments, aligned case under the parallel-class implication\n";
    }
}
