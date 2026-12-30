#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Mask = std::uint64_t;
using Vector = std::array<int, 4>;
using Forms = std::array<int, 10>;
using Matrix = std::array<Vector, 4>;
using Pair = std::pair<int, int>;

constexpr Mask bit(int index) { return Mask{1} << index; }
constexpr Mask axes = bit(0) | bit(1) | bit(4) | bit(13);
constexpr int max_size = 11;

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int encode(const Vector& v) {
    return ((v[0] * 3 + v[1]) * 3 + v[2]) * 3 + v[3];
}

Vector decode(int code) {
    Vector v{};
    for (auto item = v.rbegin(); item != v.rend(); ++item) {
        *item = code % 3;
        code /= 3;
    }
    return v;
}

Vector normalize(Vector v) {
    for (int value : v) {
        if (value == 1) {
            return v;
        }
        if (value == 2) {
            for (int& coordinate : v) {
                coordinate = (2 * coordinate) % 3;
            }
            return v;
        }
    }
    return v;
}

std::vector<int> members(Mask mask) {
    std::vector<int> result;
    while (mask) {
        result.push_back(std::countr_zero(mask));
        mask &= mask - 1;
    }
    return result;
}

struct Geometry {
    std::array<Vector, 40> points{};
    std::array<Forms, 40> evaluations{};
    std::array<int, 81> index{};

    Geometry() {
        index.fill(-1);
        int point = 0;
        for (int code = 1; code < 81; ++code) {
            Vector v = decode(code);
            if (v != normalize(v)) {
                continue;
            }
            points.at(point) = v;
            index[code] = point;
            int monomial = 0;
            for (int i = 0; i < 4; ++i) {
                for (int j = i; j < 4; ++j) {
                    evaluations[point][monomial++] = (v[i] * v[j]) % 3;
                }
            }
            ++point;
        }
        require(point == 40, "projective point count");
        require(points[0] == Vector{0, 0, 0, 1} && points[1] == Vector{0, 0, 1, 0} &&
                points[4] == Vector{0, 1, 0, 0} && points[13] == Vector{1, 0, 0, 0},
                "axis indices");
    }
};

// Two disjoint bitsets record positions with coefficients 1 and 2.
struct Trits {
    unsigned ones = 0;
    unsigned twos = 0;

    Trits negated() const { return {twos, ones}; }
    unsigned support() const { return ones | twos; }

    Trits plus(Trits other) const {
        unsigned zero = ~support();
        unsigned other_zero = ~other.support();
        return {
            (zero & other.ones) | (ones & other_zero) | (twos & other.twos),
            (zero & other.twos) | (twos & other_zero) | (ones & other.ones),
        };
    }

    int at(int index) const {
        return ((ones >> index) & 1U) + 2 * ((twos >> index) & 1U);
    }

    void set(int index, int trit) {
        if (trit == 1) {
            ones |= 1U << index;
        } else if (trit == 2) {
            twos |= 1U << index;
        }
    }

    bool operator==(const Trits&) const = default;
};

using Equations = std::array<Trits, 10>;

void append(Equations& rows, const Forms& point, int column) {
    for (int monomial = 0; monomial < 10; ++monomial) {
        rows[monomial].set(column, point[monomial]);
    }
}

enum Status { zero_coordinate, repeated_opposition, clean };

struct Verdict {
    Status status;
    int nullity;
    int pairs;
};

Verdict test(Equations rows, int size) {
    std::array<int, 10> pivot_columns{};
    unsigned pivots = 0;
    int rank = 0;
    for (int col = 0; col < size && rank < 10; ++col) {
        int pivot_row = rank;
        while (pivot_row < 10 && rows[pivot_row].at(col) == 0) {
            ++pivot_row;
        }
        if (pivot_row == 10) {
            continue;
        }
        std::swap(rows[rank], rows[pivot_row]);
        if (rows[rank].at(col) == 2) {
            rows[rank] = rows[rank].negated();
        }
        for (int row = 0; row < 10; ++row) {
            if (row == rank) {
                continue;
            }
            int entry = rows[row].at(col);
            if (entry != 0) {
                const Trits delta = entry == 1 ? rows[rank].negated() : rows[rank];
                rows[row] = rows[row].plus(delta);
            }
        }
        pivot_columns[rank++] = col;
        pivots |= 1U << col;
    }

    const unsigned frees = ((1U << size) - 1) ^ pivots;
    std::array<Trits, max_size> signatures{};
    for (int row = 0; row < rank; ++row) {
        const Trits coefficients = rows[row];
        Trits signature{coefficients.twos & frees, coefficients.ones & frees};
        if (signature.support() == 0) {
            return {zero_coordinate, size - rank, 0};
        }
        signatures[pivot_columns[row]] = signature;
    }
    for (int col = 0; col < size; ++col) {
        signatures[col].ones |= frees & (1U << col);
    }

    std::array<int, max_size> degrees{};
    int pairs = 0;
    for (int i = 0; i < size; ++i) {
        for (int j = i + 1; j < size; ++j) {
            if (signatures[i] == signatures[j].negated()) {
                if (++degrees[i] > 1 || ++degrees[j] > 1) {
                    return {repeated_opposition, size - rank, 0};
                }
                ++pairs;
            }
        }
    }
    return {clean, size - rank, pairs};
}

struct Counts {
    std::uint64_t checked = 0;
    std::uint64_t zeros = 0;
    std::uint64_t repeated = 0;
    std::uint64_t isolated = 0;
    std::uint64_t unopposed = 0;
};

struct Census {
    const Geometry& geometry;
    const std::vector<int> other_points;
    std::array<Counts, max_size + 1> counts{};
    std::map<Mask, Verdict> survivors;
    Mask repeated_control = 0;

    explicit Census(const Geometry& model)
        : geometry(model), other_points(members(((bit(40) - 1) ^ axes))) {}

    void visit(const Equations& rows, int size, int next, Mask mask) {
        Counts& count = counts[size];
        ++count.checked;
        const Verdict result = test(rows, size);
        if (result.status == zero_coordinate) {
            ++count.zeros;
        } else if (result.status == repeated_opposition) {
            ++count.repeated;
            if (size == max_size && repeated_control == 0) {
                repeated_control = mask;
            }
        } else {
            if (result.pairs == 0) {
                ++count.unopposed;
            } else {
                ++count.isolated;
            }
            if (size == max_size) {
                require(survivors.try_emplace(mask, result).second, "duplicate census mask");
            }
        }
        if (size == max_size) {
            return;
        }
        for (int k = next; k < 36; ++k) {
            int index = other_points[k];
            Equations enlarged = rows;
            append(enlarged, geometry.evaluations[index], size);
            visit(enlarged, size + 1, k + 1, mask | bit(index));
        }
    }

    void run() {
        Equations rows{};
        const auto indices = members(axes);
        for (int column = 0; column < 4; ++column) {
            append(rows, geometry.evaluations[indices[column]], column);
        }
        visit(rows, 4, 0, axes);
    }
};

Vector multiply(const Matrix& matrix, const Vector& v) {
    Vector image{};
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            image[row] += matrix[row][col] * v[col];
        }
        image[row] %= 3;
    }
    return image;
}

bool inverse_basis(const Geometry& geometry, Vector basis, Matrix& inverse) {
    std::array<std::array<int, 8>, 4> augmented{};
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            augmented[row][col] = geometry.points[basis[col]][row];
        }
        augmented[row][4 + row] = 1;
    }
    for (int col = 0; col < 4; ++col) {
        int row = col;
        while (row < 4 && augmented[row][col] == 0) {
            ++row;
        }
        if (row == 4) {
            return false;
        }
        std::swap(augmented[col], augmented[row]);
        int value = augmented[col][col];
        for (int& entry : augmented[col]) {
            entry = (entry * value) % 3;
        }
        for (row = 0; row < 4; ++row) {
            if (row == col) {
                continue;
            }
            int scale = 3 - augmented[row][col];
            for (int j = 0; j < 8; ++j) {
                augmented[row][j] = (augmented[row][j] + scale * augmented[col][j]) % 3;
            }
        }
    }
    for (int row = 0; row < 4; ++row) {
        std::copy_n(augmented[row].begin() + 4, 4, inverse[row].begin());
    }
    for (int col = 0; col < 4; ++col) {
        Vector axis{};
        axis[col] = 1;
        require(multiply(inverse, geometry.points[basis[col]]) == axis, "inverse basis product");
    }
    return true;
}

struct Orbit {
    int ordered_bases = 0;
    std::set<Mask> images;
};

Orbit normalized_orbit(const Geometry& geometry, const std::vector<int>& points) {
    Orbit result;
    for (int a : points) {
        for (int b : points) {
            for (int c : points) {
                for (int d : points) {
                    Matrix inverse{};
                    if (!inverse_basis(geometry, {a, b, c, d}, inverse)) {
                        continue;
                    }
                    ++result.ordered_bases;
                    for (unsigned signs = 0; signs < 8; ++signs) {
                        Matrix map = inverse;
                        // Multiplying all rows by 2 changes no projective point.
                        for (int row = 1; row < 4; ++row) {
                            int scalar = 1 + ((signs >> (row - 1)) & 1U);
                            for (int& entry : map[row]) {
                                entry = (entry * scalar) % 3;
                            }
                        }
                        Mask mapped = 0;
                        for (int point : points) {
                            Vector image = normalize(multiply(map, geometry.points[point]));
                            int index = geometry.index[encode(image)];
                            require(index >= 0, "invalid mapped point");
                            mapped |= bit(index);
                        }
                        require(std::popcount(mapped) == max_size && (mapped & axes) == axes,
                                "matrix image is not axis-normalized");
                        result.images.insert(mapped);
                    }
                }
            }
        }
    }
    return result;
}

struct BruteKernel {
    int words = 0;
    unsigned support = 0;
    std::set<Pair> opposites;
};

BruteKernel brute_kernel(const Geometry& geometry, const std::vector<int>& points) {
    BruteKernel result;
    const int size = static_cast<int>(points.size());
    int choices = 1;
    for (int i = 0; i < size; ++i) {
        choices *= 3;
        for (int j = i + 1; j < size; ++j) {
            result.opposites.emplace(points[i], points[j]);
        }
    }
    for (int packed = 0; packed < choices; ++packed) {
        Forms sum{};
        std::array<int, max_size> u{};
        int remaining = packed;
        for (int col = 0; remaining > 0; ++col) {
            int value = remaining % 3;
            remaining /= 3;
            u[col] = value;
            for (int k = 0; k < 10; ++k) {
                sum[k] += value * geometry.evaluations[points[col]][k];
            }
        }
        if (std::any_of(sum.begin(), sum.end(), [](int value) { return value % 3 != 0; })) {
            continue;
        }
        ++result.words;
        for (int i = 0; i < size; ++i) {
            if (u[i] != 0) {
                result.support |= 1U << i;
            }
            for (int j = i + 1; j < size; ++j) {
                if ((u[i] + u[j]) % 3 != 0) {
                    result.opposites.erase({points[i], points[j]});
                }
            }
        }
    }
    return result;
}

Verdict control(const Geometry& geometry, Mask mask, Status expected) {
    auto points = members(mask);
    Equations rows{};
    int size = static_cast<int>(points.size());
    for (int col = 0; col < size; ++col) {
        append(rows, geometry.evaluations[points[col]], col);
    }
    Verdict fast = test(rows, size);
    BruteKernel brute = brute_kernel(geometry, points);
    Status checked = clean;
    if (brute.support != (1U << size) - 1) {
        checked = zero_coordinate;
    } else {
        std::array<int, 40> degrees{};
        for (auto [left, right] : brute.opposites) {
            ++degrees[left];
            ++degrees[right];
        }
        if (*std::max_element(degrees.begin(), degrees.end()) > 1) {
            checked = repeated_opposition;
        }
    }
    int words = 1;
    for (int i = 0; i < fast.nullity; ++i) {
        words *= 3;
    }
    require(words == brute.words && fast.status == checked && checked == expected &&
            (checked != clean || fast.pairs == static_cast<int>(brute.opposites.size())),
            "direct kernel enumeration disagrees with census or expected status");
    std::cout << "control mask=" << mask << " nullity=" << fast.nullity
              << " kernel_words=" << brute.words << " status=" << checked;
    if (checked != zero_coordinate) {
        std::cout << " opposite_pairs=";
        for (auto [left, right] : brute.opposites) {
            std::cout << ' ' << left << ',' << right;
        }
    }
    std::cout << '\n';
    return fast;
}

void check_quadratics(const Geometry& geometry, Mask deletion, Pair pair) {
    auto [left, right] = pair;
    const Mask pair_mask = bit(left) | bit(right);
    const auto constraints = members(deletion ^ pair_mask);
    require((deletion & pair_mask) == pair_mask && constraints.size() == 9, "pair in deletion");
    int found = 0;
    int opposite_value = 0;
    Mask support = 0;
    for (int packed = 0; packed < 59049; ++packed) {
        Forms coefficients{};
        int remaining = packed;
        for (int& coefficient : coefficients) {
            coefficient = remaining % 3;
            remaining /= 3;
        }
        auto evaluate = [&](int point) {
            int sum = 0;
            for (int k = 0; k < 10; ++k) {
                sum += coefficients[k] * geometry.evaluations[point][k];
            }
            return sum % 3;
        };
        if (std::any_of(constraints.begin(), constraints.end(),
                        [&](int index) { return evaluate(index) != 0; })) {
            continue;
        }
        ++found;
        int value = evaluate(left);
        require(value == evaluate(right), "quadratic evaluations differ on the selected pair");
        opposite_value += value != 0;
        for (int index = 0; index < 40; ++index) {
            if (evaluate(index) != 0) {
                support |= bit(index);
            }
        }
    }
    require(found == 27 && opposite_value == 18 && std::popcount(support) == 30 &&
            (support & deletion) == pair_mask, "quadratic dimension or support differs");
    std::cout << "quadratics mask=" << deletion << " pair=" << left << ',' << right
              << " constraints_rank=7 nullity=3 count=" << found
              << " equal_nonzero_count=" << opposite_value << " support_size="
              << std::popcount(support) << " support_mask=" << support
              << " outside_support=" << (bit(40) - 1 - support) << '\n';
}

struct Candidate {
    Mask mask;
    Pair selected_pair;
    Mask affine_line = 0;
};

void check_affine_line(const Geometry& geometry, Mask deletion, Mask expected) {
    constexpr Mask at_infinity = bit(13) - 1;
    require(std::popcount(deletion & at_infinity) == 8, "deletions at infinity");
    auto affine = members(deletion & ~at_infinity);
    require(affine.size() == 3, "three affine deletions");
    Vector left = geometry.points[affine[0]];
    Vector right = geometry.points[affine[1]];
    Vector sum{}, difference{};
    for (int i = 0; i < 4; ++i) {
        sum[i] = (left[i] + right[i]) % 3;
        difference[i] = (left[i] + 3 - right[i]) % 3;
    }
    int third = geometry.index[encode(normalize(sum))];
    int direction = geometry.index[encode(normalize(difference))];
    require(third == affine[2] && direction >= 0 && direction < 13, "affine collinearity");
    const Mask line = (deletion & ~at_infinity) | bit(direction);
    require(line == expected, "deleted affine line differs");
    std::cout << "geometry mask=" << deletion << " line=" << line << " visible_at_infinity=";
    for (int i : members(at_infinity & ~deletion)) {
        std::cout << ' ' << i;
    }
    std::cout << '\n';
}

int main() {
    const Geometry geometry;
    Census census(geometry);
    census.run();
    std::cout << "size checked zero repeated unopposed isolated\n";
    std::uint64_t choose = 1;
    std::uint64_t total = 0;
    const std::array<Counts, 7> reference{{
        {1, 1, 0, 0, 0}, {36, 36, 0, 0, 0}, {630, 630, 0, 0, 0},
        {7140, 7140, 0, 0, 0}, {58905, 58772, 130, 0, 3},
        {376992, 375224, 1756, 0, 12}, {1947792, 1922484, 24344, 768, 196},
    }};
    for (int size = 4; size <= max_size; ++size) {
        const Counts c = census.counts[size];
        require(c.checked == choose && c.checked == c.zeros + c.repeated + c.unopposed + c.isolated,
                "census count does not match binomial coefficient or tally");
        std::cout << size << ' ' << c.checked << ' ' << c.zeros << ' ' << c.repeated
                  << ' ' << c.unopposed << ' ' << c.isolated << '\n';
        if (size <= 10) {
            Counts prior = reference[size - 4];
            require(c.checked == prior.checked && c.zeros == prior.zeros &&
                    c.repeated == prior.repeated && c.unopposed == prior.unopposed &&
                    c.isolated == prior.isolated, "prior census disagreement");
        }
        choose = choose * (40 - size) / (size - 3);
        total += c.checked;
    }
    std::cout << "total_checked=" << total << '\n';

    control(geometry, axes, zero_coordinate);
    require(census.repeated_control != 0, "no negative control with repeated opposition");
    control(geometry, census.repeated_control, repeated_opposition);
    require(control(geometry, 4311754519ULL, clean).pairs == 3, "ten-deletion positive control");

    const std::array<Candidate, 8> candidates{{
        {59223ULL, {1, 8}},
        {8598333271ULL, {1, 8}},
        {4311753151ULL, {7, 8}},
        {144847131ULL, {23, 27}},
        {4311756567ULL, {}, 4311752768ULL},
        {4311754047ULL, {}, 4311752768ULL},
        {2238839ULL, {}, 2236420ULL},
        {4311757215ULL, {}, 4311752768ULL},
    }};
    std::map<Mask, Mask> owner;
    int duplicate_images = 0;
    int orbit_only = 0;
    for (const Candidate& candidate : candidates) {
        const auto points = members(candidate.mask);
        require(points.size() == max_size, "representative must have eleven deletions");
        Verdict verdict = control(geometry, candidate.mask, clean);
        const bool isolated = candidate.affine_line == 0;
        require((verdict.pairs > 0) == isolated, "representative opposite-pair type");
        if (isolated) {
            require(brute_kernel(geometry, points).opposites.contains(candidate.selected_pair),
                    "selected pair is not opposite");
            check_quadratics(geometry, candidate.mask, candidate.selected_pair);
        } else {
            check_affine_line(geometry, candidate.mask, candidate.affine_line);
        }
        Orbit orbit = normalized_orbit(geometry, points);
        require(!orbit.images.empty() && (8 * orbit.ordered_bases) % orbit.images.size() == 0,
                "empty orbit or nonintegral stabilizer");
        int failed = 0;
        for (Mask image : orbit.images) {
            if (!owner.try_emplace(image, candidate.mask).second) {
                ++duplicate_images;
            }
            auto it = census.survivors.find(image);
            if (it == census.survivors.end()) {
                ++failed;
            } else {
                require(it->second.pairs == verdict.pairs && it->second.nullity == verdict.nullity,
                        "projectively equivalent survivor differs in algebraic invariants");
            }
        }
        orbit_only += failed;
        std::cout << "orbit mask=" << candidate.mask << " ordered_bases=" << orbit.ordered_bases
                  << " projective_maps=" << 8 * orbit.ordered_bases << " distinct_images="
                  << orbit.images.size() << " images_outside_census=" << failed << '\n';
    }
    int census_only = 0;
    for (const auto& [mask, verdict] : census.survivors) {
        if (!owner.contains(mask)) {
            ++census_only;
        }
    }
    std::cout << "survivors=" << census.survivors.size() << " orbit_union=" << owner.size()
              << " census_only=" << census_only << " orbit_only=" << orbit_only
              << " images_shared_by_classes=" << duplicate_images << '\n';
    require(census_only == 0 && orbit_only == 0 && duplicate_images == 0, "orbit comparison failed");
    std::cout << "PASS\n";
}
