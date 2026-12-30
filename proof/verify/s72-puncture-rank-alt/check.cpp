#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

using Mask = std::uint64_t;
using Vector = std::array<int, 4>;
using Points = std::array<int, 10>;
using Column = std::array<int, 10>;

constexpr Mask axes = 15;
constexpr unsigned star = 1;
constexpr unsigned path = 2;

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

Mask bit(int i) {
    return Mask{1} << i;
}

int trit_index(const Vector& v) {
    int index = 0;
    for (int x : v) {
        index = 3 * index + x;
    }
    return index;
}

Vector normalize(Vector v) {
    for (int x : v) {
        if (x == 2) {
            for (int& y : v) {
                y = (2 * y) % 3;
            }
            return v;
        }
        if (x == 1) {
            return v;
        }
    }
    throw std::runtime_error("attempted to normalize zero");
}

struct Geometry {
    std::vector<Vector> points;
    std::array<Column, 40> columns{};
    std::array<std::array<Mask, 40>, 40> line_through{};
    std::vector<Mask> lines;
    std::unordered_map<Mask, unsigned> template_subsets;
    int star_templates = 0;
    int path_templates = 0;

    Geometry() {
        for (int i = 0; i < 4; ++i) {
            Vector e{};
            e[i] = 1;
            points.push_back(e);
        }
        for (int i = 1; i < 81; ++i) {
            int remaining = i;
            Vector point{};
            for (int j = 3; j >= 0; --j) {
                point[j] = remaining % 3;
                remaining /= 3;
            }
            if (point == normalize(point) && i != 1 && i != 3 &&
                i != 9 && i != 27) {
                points.push_back(point);
            }
        }
        require(points.size() == 40, "wrong projective point count");

        std::array<int, 81> ids;
        ids.fill(-1);
        for (int i = 0; i < 40; ++i) {
            ids[trit_index(points[i])] = i;
            int row = 0;
            for (int j = 0; j < 4; ++j) {
                for (int k = j; k < 4; ++k) {
                    columns[i][row++] = (points[i][j] * points[i][k]) % 3;
                }
            }
        }

        std::set<Mask> distinct_lines;
        for (int i = 0; i < 40; ++i) {
            for (int j = i + 1; j < 40; ++j) {
                Mask line = bit(i) | bit(j);
                for (int scalar : {1, 2}) {
                    Vector v{};
                    for (int k = 0; k < 4; ++k) {
                        v[k] = (points[i][k] + scalar * points[j][k]) % 3;
                    }
                    int id = ids[trit_index(normalize(v))];
                    require(id >= 0, "missing normalized point");
                    line |= bit(id);
                }
                require(std::popcount(line) == 4, "wrong line size");
                line_through[i][j] = line_through[j][i] = line;
                distinct_lines.insert(line);
            }
        }
        lines.assign(distinct_lines.begin(), distinct_lines.end());
        require(lines.size() == 130, "wrong projective line count");

        std::unordered_map<Mask, unsigned> templates;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            Mask a = lines[i];
            for (std::size_t j = i + 1; j < lines.size(); ++j) {
                Mask b = lines[j];
                for (std::size_t k = j + 1; k < lines.size(); ++k) {
                    Mask c = lines[k];
                    Mask full = a | b | c;
                    if ((full & axes) != axes) {
                        continue;
                    }
                    if ((a & b & c) != 0) {
                        templates[full] |= star;
                    }
                    int intersections = int((a & b) != 0) +
                                        int((a & c) != 0) +
                                        int((b & c) != 0);
                    if (intersections == 2) {
                        templates[full] |= path;
                    }
                }
            }
        }
        for (const auto& [full, kind] : templates) {
            require(std::popcount(full) == 10, "wrong template size");
            star_templates += (kind & star) != 0;
            path_templates += (kind & path) != 0;
            Mask extras = full & ~axes;
            for (Mask subset = extras;; subset = (subset - 1) & extras) {
                template_subsets[axes | subset] |= kind;
                if (subset == 0) {
                    break;
                }
            }
        }
    }

    bool is_cap(Mask set) const {
        for (Mask line : lines) {
            if (std::popcount(line & set) >= 3) {
                return false;
            }
        }
        return true;
    }

    unsigned template_kind(Mask set) const {
        auto item = template_subsets.find(set);
        return item == template_subsets.end() ? 0 : item->second;
    }

    std::string format(Mask set) const {
        std::string text;
        for (int i = 0; i < 40; ++i) {
            if ((set & bit(i)) != 0) {
                if (!text.empty()) {
                    text += " ";
                }
                for (int digit : points[i]) {
                    text += char('0' + digit);
                }
            }
        }
        return text;
    }
};

enum class Outcome { zero_coordinate, opposite_pair, repeated_opposition, accepted };

struct CodeResult {
    int dimension;
    Outcome outcome;
    int first = -1;
    int second = -1;
    int third = -1;
    int opposite_pairs = 0;
};

std::string name(Outcome outcome) {
    switch (outcome) {
    case Outcome::zero_coordinate:
        return "zero_coordinate";
    case Outcome::opposite_pair:
        return "opposite_pair";
    case Outcome::repeated_opposition:
        return "repeated_opposition";
    case Outcome::accepted:
        return "accepted";
    }
    throw std::runtime_error("unknown outcome");
}

int negate_signature(int signature) {
    int negated = 0;
    for (int place = 1; signature > 0; place *= 3, signature /= 3) {
        negated += place * ((3 - signature % 3) % 3);
    }
    return negated;
}

CodeResult inspect_code(const Geometry& geometry, const Points& points, int n,
                        bool allow_isolated_opposition = false) {
    constexpr int negative[3] = {0, 2, 1};
    constexpr int subtract[3][3] = {{0, 2, 1}, {1, 0, 2}, {2, 1, 0}};
    std::array<Column, 10> matrix{};
    for (int column = 0; column < n; ++column) {
        for (int row = 0; row < 10; ++row) {
            matrix[row][column] = geometry.columns[points[column]][row];
        }
    }

    std::array<int, 10> pivots{};
    std::array<int, 6> free_columns{};
    int rank = 0;
    int dimension = 0;
    for (int column = 0; column < n; ++column) {
        int pivot_row = rank;
        while (pivot_row < 10 && matrix[pivot_row][column] == 0) {
            ++pivot_row;
        }
        if (pivot_row == 10) {
            free_columns[dimension++] = column;
            continue;
        }
        std::swap(matrix[pivot_row], matrix[rank]);
        if (matrix[rank][column] == 2) {
            for (int j = column; j < n; ++j) {
                matrix[rank][j] = negative[matrix[rank][j]];
            }
        }
        for (int row = 0; row < 10; ++row) {
            int value = matrix[row][column];
            if (row == rank || value == 0) {
                continue;
            }
            const int scale[3] = {0, value, negative[value]};
            for (int j = column; j < n; ++j) {
                matrix[row][j] = subtract[matrix[row][j]][scale[matrix[rank][j]]];
            }
        }
        pivots[rank++] = column;
    }

    // Each trit of a signature is the coordinate's value on one kernel basis word.
    std::array<int, 10> signatures{};
    int place = 1;
    for (int i = 0; i < dimension; ++i) {
        int free_column = free_columns[i];
        signatures[free_column] = place;
        for (int row = 0; row < rank; ++row) {
            signatures[pivots[row]] += place * negative[matrix[row][free_column]];
        }
        place *= 3;
    }
    for (int i = 0; i < n; ++i) {
        if (signatures[i] == 0) {
            return {dimension, Outcome::zero_coordinate, i};
        }
    }
    int opposite_pairs = 0;
    for (int i = 0; i < n; ++i) {
        int negated = negate_signature(signatures[i]);
        int first_partner = -1;
        for (int j = 0; j < n; ++j) {
            if (j == i || signatures[j] != negated) {
                continue;
            }
            if (!allow_isolated_opposition) {
                return {dimension, Outcome::opposite_pair, i, j};
            }
            if (first_partner >= 0) {
                return {dimension, Outcome::repeated_opposition, i, first_partner, j};
            }
            first_partner = j;
            opposite_pairs += i < j;
        }
    }
    return {dimension, Outcome::accepted, -1, -1, -1, opposite_pairs};
}

struct Counts {
    std::uint64_t checked = 0;
    std::uint64_t zero_coordinate = 0;
    std::uint64_t opposite_pair = 0;
    std::uint64_t opposite_outside = 0;
    std::uint64_t repeated_opposition = 0;
    std::uint64_t accepted_with_opposition = 0;
    std::uint64_t accepted = 0;
    std::uint64_t cap = 0;
    std::array<std::uint64_t, 4> kinds{};
    std::uint64_t unexplained = 0;
};

struct Census {
    const Geometry& geometry;
    const bool allow_isolated_opposition;
    std::array<Counts, 11> by_size{};
    std::array<std::array<std::uint64_t, 7>, 11> accepted_by_dimension{};
    std::array<std::uint64_t, 6> extras_by_pair_count{};
    std::optional<Mask> first_cap;
    std::optional<Mask> first_opposite_outside;
    std::optional<Mask> first_repeated;
    std::optional<Mask> first_unexplained;
    std::set<Mask> extra_cases;

    explicit Census(const Geometry& g, bool allow_isolated = false)
        : geometry(g), allow_isolated_opposition(allow_isolated) {}

    void enumerate(Points& points, Mask set, int n, int next) {
        Counts& count = by_size[n];
        ++count.checked;
        CodeResult result = inspect_code(geometry, points, n, allow_isolated_opposition);
        if (result.outcome == Outcome::zero_coordinate) {
            ++count.zero_coordinate;
        } else if (result.outcome == Outcome::opposite_pair) {
            ++count.opposite_pair;
            if (geometry.template_kind(set) == 0 &&
                (n != 10 || !geometry.is_cap(set))) {
                ++count.opposite_outside;
                if (!first_opposite_outside) {
                    first_opposite_outside = set;
                }
            }
        } else if (result.outcome == Outcome::repeated_opposition) {
            ++count.repeated_opposition;
            if (!first_repeated) {
                first_repeated = set;
            }
        } else {
            ++count.accepted;
            count.accepted_with_opposition += result.opposite_pairs > 0;
            ++accepted_by_dimension[n][result.dimension];
            unsigned kind = geometry.template_kind(set);
            bool cap = n == 10 && geometry.is_cap(set);
            if (cap) {
                ++count.cap;
                if (!first_cap) {
                    first_cap = set;
                }
            }
            if (kind != 0) {
                ++count.kinds[kind];
            }
            if (!cap && kind == 0) {
                ++count.unexplained;
                if (allow_isolated_opposition) {
                    extra_cases.insert(set);
                    ++extras_by_pair_count.at(result.opposite_pairs);
                }
                if (!first_unexplained) {
                    first_unexplained = set;
                }
            }
            require(!cap || kind == 0, "ten-cap unexpectedly lies in a line template");
        }

        if (n < 10) {
            for (int i = next; i < 40; ++i) {
                points[n] = i;
                enumerate(points, set | bit(i), n + 1, i + 1);
            }
        }
    }
};

// Cross-check controls by enumerating every coefficient vector in F_3^n.
void check_control(const Geometry& geometry, Mask set, const char* label,
                   Outcome expected, unsigned expected_kind, bool expected_cap,
                   bool allow_isolated_opposition = false, int expected_pairs = 0) {
    Points points{};
    int n = 0;
    int assignments = 1;
    for (int i = 0; i < 40; ++i) {
        if ((set & bit(i)) != 0) {
            points[n++] = i;
            assignments *= 3;
        }
    }

    int word_count = 0;
    std::array<bool, 10> nonzero{};
    std::array<std::array<bool, 10>, 10> nonzero_sum{};
    for (int assignment = 0; assignment < assignments; ++assignment) {
        Points trits{};
        int remaining = assignment;
        for (int j = 0; j < n; ++j) {
            trits[j] = remaining % 3;
            remaining /= 3;
        }
        bool kernel_word = true;
        for (int row = 0; row < 4 && kernel_word; ++row) {
            for (int column = 0; column < 4 && kernel_word; ++column) {
                int sum = 0;
                for (int j = 0; j < n; ++j) {
                    const Vector& v = geometry.points[points[j]];
                    sum += trits[j] * v[row] * v[column];
                }
                kernel_word = sum % 3 == 0;
            }
        }
        if (!kernel_word) {
            continue;
        }
        ++word_count;
        for (int i = 0; i < n; ++i) {
            nonzero[i] |= trits[i] != 0;
            for (int j = i + 1; j < n; ++j) {
                nonzero_sum[i][j] |= (trits[i] + trits[j]) % 3 != 0;
            }
        }
    }

    CodeResult result = inspect_code(geometry, points, n, allow_isolated_opposition);
    int nullspace_size = 1;
    for (int i = 0; i < result.dimension; ++i) {
        nullspace_size *= 3;
    }
    Outcome brute = Outcome::accepted;
    int pair_count = 0;
    std::array<int, 10> opposition_degree{};
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (!nonzero_sum[i][j]) {
                ++pair_count;
                ++opposition_degree[i];
                ++opposition_degree[j];
            }
        }
    }
    for (int i = 0; i < n; ++i) {
        if (!nonzero[i]) {
            brute = Outcome::zero_coordinate;
            break;
        }
        if (allow_isolated_opposition && opposition_degree[i] >= 2) {
            brute = Outcome::repeated_opposition;
        } else if (!allow_isolated_opposition && opposition_degree[i] >= 1) {
            brute = Outcome::opposite_pair;
        }
    }
    if (allow_isolated_opposition && brute == Outcome::accepted) {
        require(result.opposite_pairs == pair_count && pair_count == expected_pairs,
                "control disagrees on number of isolated opposite pairs");
    }
    require(word_count == nullspace_size, "control disagrees on kernel size");
    require(brute == expected && result.outcome == expected, "control disagrees on outcome");
    require(geometry.template_kind(set) == expected_kind, "control has wrong template kind");
    require(geometry.is_cap(set) == expected_cap, "control has wrong cap status");

    std::cout << "control " << label << " n=" << n << " assignments=" << assignments
              << " kernel_words=" << word_count << " status=" << name(brute)
              << " templates=" << expected_kind << " cap=" << expected_cap;
    if (allow_isolated_opposition) {
        std::cout << " opposite_pairs=" << pair_count;
    }
    std::cout << '\n';
    std::cout << "  points " << geometry.format(set) << '\n';
    if (brute == Outcome::zero_coordinate) {
        require(!nonzero[result.first], "coordinate witness is not identically zero");
        std::cout << "  zero coordinate " << geometry.format(bit(points[result.first])) << '\n';
    } else if (brute == Outcome::opposite_pair) {
        require(!nonzero_sum[result.first][result.second], "pair witness does not sum to zero");
        std::cout << "  opposite pair "
                  << geometry.format(bit(points[result.first]) | bit(points[result.second])) << '\n';
    } else if (brute == Outcome::repeated_opposition) {
        require(!nonzero_sum[std::min(result.first, result.second)]
                            [std::max(result.first, result.second)] &&
                !nonzero_sum[std::min(result.first, result.third)]
                            [std::max(result.first, result.third)] &&
                result.second != result.third,
                "repeated opposition witness does not cancel");
        std::cout << "  opposition center " << geometry.format(bit(points[result.first]))
                  << " partners "
                  << geometry.format(bit(points[result.second]) | bit(points[result.third])) << '\n';
    } else if (allow_isolated_opposition && brute == Outcome::accepted) {
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j < n; ++j) {
                if (!nonzero_sum[i][j]) {
                    std::cout << "  isolated pair "
                              << geometry.format(bit(points[i]) | bit(points[j])) << '\n';
                }
            }
        }
    }
}

using Matrix = std::array<Vector, 4>;

std::optional<Matrix> basis_to_axes(const Geometry& geometry, const Vector& basis) {
    std::array<std::array<int, 8>, 4> augmented{};
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            augmented[row][col] = geometry.points[basis[col]][row];
        }
        augmented[row][4 + row] = 1;
    }
    for (int col = 0; col < 4; ++col) {
        int pivot = col;
        while (pivot < 4 && augmented[pivot][col] == 0) {
            ++pivot;
        }
        if (pivot == 4) {
            return std::nullopt;
        }
        std::swap(augmented[col], augmented[pivot]);
        int entry = augmented[col][col];
        for (int& x : augmented[col]) {
            x = (x * entry) % 3;
        }
        for (int row = 0; row < 4; ++row) {
            if (row == col) {
                continue;
            }
            int scale = 3 - augmented[row][col];
            for (int j = 0; j < 8; ++j) {
                augmented[row][j] = (augmented[row][j] + scale * augmented[col][j]) % 3;
            }
        }
    }
    Matrix inverse{};
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            inverse[row][col] = augmented[row][4 + col];
        }
    }
    return inverse;
}

struct Orbit {
    Mask original = 0;
    int ordered_bases = 0;
    std::set<Mask> containing_axes;
};

Orbit canonical_orbit(const Geometry& geometry, Mask lex_mask) {
    std::vector<int> members;
    std::array<int, 81> ids;
    ids.fill(-1);
    for (int i = 0; i < 40; ++i) {
        ids[trit_index(geometry.points[i])] = i;
    }
    int lex_index = 0;
    Orbit orbit;
    for (int i : ids) {
        if (i >= 0) {
            if ((lex_mask & bit(lex_index)) != 0) {
                members.push_back(i);
                orbit.original |= bit(i);
            }
            ++lex_index;
        }
    }
    require(lex_index == 40 && members.size() == 10, "wrong canonical mask size");

    for (int a : members) {
        for (int b : members) {
            for (int c : members) {
                for (int d : members) {
                    auto inverse = basis_to_axes(geometry, {a, b, c, d});
                    if (!inverse) {
                        continue;
                    }
                    ++orbit.ordered_bases;
                    for (int signs = 0; signs < 8; ++signs) {
                        Mask image = 0;
                        for (int i : members) {
                            Vector v{};
                            for (int row = 0; row < 4; ++row) {
                                int sum = 0;
                                for (int col = 0; col < 4; ++col) {
                                    sum += (*inverse)[row][col] * geometry.points[i][col];
                                }
                                int scale = row == 0 ? 1 : 1 + ((signs >> (row - 1)) & 1);
                                v[row] = (scale * sum) % 3;
                            }
                            int id = ids[trit_index(normalize(v))];
                            require(id >= 0, "missing transformed point");
                            image |= bit(id);
                        }
                        require((image & axes) == axes && std::popcount(image) == 10,
                                "invalid image under projective basis transform");
                        orbit.containing_axes.insert(image);
                    }
                }
            }
        }
    }
    return orbit;
}

int run_repeated(const Geometry& geometry) {
    Census census(geometry, true);
    Points points{0, 1, 2, 3};
    census.enumerate(points, axes, 4, 4);
    std::cout << "n checked zero_coordinate repeated_opposition accepted accepted_with_opposition "
                 "ten_cap star_only path_only both extra\n";
    std::uint64_t binomial = 1;
    for (int n = 4; n <= 10; ++n) {
        const Counts& c = census.by_size[n];
        require(c.checked == binomial, "enumeration count disagrees with binomial coefficient");
        require(c.checked == c.zero_coordinate + c.repeated_opposition + c.accepted,
                "algebraic counts do not partition the enumeration");
        require(c.accepted == c.cap + c.kinds[star] + c.kinds[path] + c.kinds[star | path] +
                                  c.unexplained,
                "geometric counts do not partition the survivors");
        std::cout << n << ' ' << c.checked << ' ' << c.zero_coordinate << ' '
                  << c.repeated_opposition << ' ' << c.accepted << ' '
                  << c.accepted_with_opposition << ' ' << c.cap << ' '
                  << c.kinds[star] << ' ' << c.kinds[path] << ' ' << c.kinds[star | path]
                  << ' ' << c.unexplained << '\n';
        binomial = binomial * (40 - n) / (n - 3);
    }
    for (int n = 4; n <= 10; ++n) {
        for (int d = 0; d <= 6; ++d) {
            std::uint64_t count = census.accepted_by_dimension[n][d];
            if (count != 0) {
                std::cout << "accepted_dimension n=" << n << " dimension=" << d
                          << " count=" << count << '\n';
            }
        }
    }
    for (std::size_t k = 0; k < census.extras_by_pair_count.size(); ++k) {
        if (census.extras_by_pair_count[k] != 0) {
            std::cout << "extra_with_isolated_pairs pairs=" << k
                      << " count=" << census.extras_by_pair_count[k] << '\n';
        }
    }

    constexpr Mask canonical = 4311754519;
    Orbit orbit = canonical_orbit(geometry, canonical);
    std::cout << "canonical_lex_mask=" << canonical << " ordered_bases=" << orbit.ordered_bases
              << " basis_transforms=" << 8 * orbit.ordered_bases
              << " distinct_images_containing_axes=" << orbit.containing_axes.size()
              << " distinct_extra_cases=" << census.extra_cases.size() << '\n';
    int outside_orbit = 0;
    int orbit_not_extra = 0;
    for (Mask set : census.extra_cases) {
        if (!orbit.containing_axes.contains(set) && ++outside_orbit == 1) {
            std::cout << "first_extra_outside_orbit " << geometry.format(set) << '\n';
        }
    }
    for (Mask set : orbit.containing_axes) {
        if (!census.extra_cases.contains(set) && ++orbit_not_extra == 1) {
            std::cout << "first_orbit_image_not_extra " << geometry.format(set) << '\n';
        }
    }
    std::cout << "extra_outside_orbit=" << outside_orbit
              << " orbit_images_not_extra=" << orbit_not_extra << '\n';

    require(census.first_repeated.has_value(), "no negative control for repeated opposition");
    Mask repeated = *census.first_repeated;
    check_control(geometry, repeated, "repeated_opposition", Outcome::repeated_opposition,
                  geometry.template_kind(repeated), geometry.is_cap(repeated), true);
    check_control(geometry, orbit.original, "canonical_under_no_opposition",
                  Outcome::opposite_pair, 0, false);
    check_control(geometry, orbit.original, "canonical_under_repeated_opposition",
                  Outcome::accepted, 0, false, true, 3);

    bool covered = outside_orbit == 0 && orbit_not_extra == 0;
    std::cout << (covered ? "PASS" : "FAIL") << '\n';
    return covered ? 0 : 1;
}

int main(int argc, char** argv) {
    const Geometry geometry;
    if (argc == 2 && std::string(argv[1]) == "--repeated") {
        return run_repeated(geometry);
    }
    require(argc == 1, "usage: check [--repeated]");
    Census census(geometry);
    Points points{0, 1, 2, 3};
    census.enumerate(points, axes, 4, 4);

    std::cout << "points=" << geometry.points.size() << " lines=" << geometry.lines.size()
              << " spanning star templates containing axes=" << geometry.star_templates
              << " spanning path templates containing axes=" << geometry.path_templates << '\n';
    std::cout << "n checked zero_coordinate opposite_pair opposite_outside accepted "
                 "ten_cap star_only path_only both unexplained\n";
    Counts total;
    std::uint64_t binomial = 1;
    for (int n = 4; n <= 10; ++n) {
        const Counts& c = census.by_size[n];
        require(c.checked == binomial, "enumeration count disagrees with binomial coefficient");
        require(c.checked == c.zero_coordinate + c.opposite_pair + c.accepted,
                "algebraic counts do not partition the enumeration");
        require(c.accepted == c.cap + c.kinds[star] + c.kinds[path] + c.kinds[star | path] +
                                  c.unexplained,
                "geometric counts do not partition the survivors");
        std::cout << n << ' ' << c.checked << ' ' << c.zero_coordinate << ' '
                  << c.opposite_pair << ' ' << c.opposite_outside << ' ' << c.accepted << ' '
                  << c.cap << ' ' << c.kinds[star] << ' ' << c.kinds[path] << ' '
                  << c.kinds[star | path] << ' ' << c.unexplained << '\n';
        total.checked += c.checked;
        total.accepted += c.accepted;
        total.unexplained += c.unexplained;
        binomial = binomial * (40 - n) / (n - 3);
    }
    std::cout << "total_checked=" << total.checked << " total_accepted=" << total.accepted
              << " total_unexplained=" << total.unexplained << '\n';
    for (int n = 4; n <= 10; ++n) {
        for (int d = 0; d <= 6; ++d) {
            std::uint64_t count = census.accepted_by_dimension[n][d];
            if (count != 0) {
                std::cout << "accepted_dimension n=" << n << " dimension=" << d
                          << " count=" << count << '\n';
            }
        }
    }
    if (census.first_unexplained) {
        std::cout << "counterexample " << geometry.format(*census.first_unexplained) << '\n';
    }

    Mask l01 = geometry.line_through[0][1];
    Mask l02 = geometry.line_through[0][2];
    Mask l03 = geometry.line_through[0][3];
    Mask l12 = geometry.line_through[1][2];
    Mask l23 = geometry.line_through[2][3];
    check_control(geometry, axes, "axes", Outcome::zero_coordinate, 3, true);
    check_control(geometry, axes | l01, "axes_plus_one_full_line",
                  Outcome::zero_coordinate, 3, false);
    require(census.first_opposite_outside.has_value(), "no negative control for pair condition");
    check_control(geometry, *census.first_opposite_outside, "full_support_outside_claim_without_pair_test",
                  Outcome::opposite_pair, 0, false);
    check_control(geometry, l01 | l02 | l03, "star", Outcome::accepted, star, false);
    check_control(geometry, l01 | l12 | l23, "path", Outcome::accepted, path, false);
    require(census.first_cap.has_value(), "no ten-cap control");
    check_control(geometry, *census.first_cap, "ten_cap", Outcome::accepted, 0, true);
    std::cout << (total.unexplained == 0 ? "PASS" : "FAIL") << '\n';
    return total.unexplained == 0 ? 0 : 1;
}
