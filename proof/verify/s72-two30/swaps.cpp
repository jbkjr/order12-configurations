#define TWO30_LIBRARY
#include "verifier.cpp"

int dot(Point a, Point b) {
    int result = 0;
    for (int i = 0; i < 4; ++i) result += a[i] * b[i];
    return result % 3;
}

Geometry lexicographic_space() {
    Geometry original = projective_space(3);
    Geometry result{original.points, {}};
    std::sort(result.points.begin(), result.points.end(), [](int a, int b) {
        return coordinates(a) < coordinates(b);
    });
    std::array<int, 40> rank{};
    for (int i = 0; i < int(rank.size()); ++i) {
        auto same = std::find(result.points.begin(), result.points.end(), original.points[i]);
        assert(same != result.points.end());
        rank[i] = same - result.points.begin();
    }
    for (Mask line : original.lines) {
        Mask sorted = 0;
        while (line) sorted |= bit(rank[take(line)]);
        result.lines.push_back(sorted);
    }
    std::sort(result.lines.begin(), result.lines.end());
    return result;
}

std::array<Mask, 3> swap_planes(const Geometry& space, int x, int y) {
    std::array<Mask, 3> planes{};
    int count = 0;
    int fixed_count = 0;
    for (int point : space.points) {
        Point normal = coordinates(point);
        if (dot(normal, coordinates(space.points[x])) || dot(normal, coordinates(space.points[y])))
            continue;
        Mask plane = 0;
        for (int i = 0; i < int(space.points.size()); ++i)
            if (!dot(normal, coordinates(space.points[i]))) plane |= bit(i);
        assert(weight(plane) == 13);
        if (normal == Point{1, 0, 0, 0}) {
            ++fixed_count;
        } else {
            assert(count < 3);
            planes[count++] = plane;
        }
    }
    assert(count == 3 && fixed_count == 1);
    return planes;
}

Geometry swap_endpoints(const Geometry& space, Mask endpoints,
                        const std::array<Mask, 3>& planes, int mask) {
    Geometry result{space.points, {}};
    int exchanged = 0;
    for (Mask line : space.lines) {
        if (weight(line & endpoints) == 1) {
            for (int i = 0; i < int(planes.size()); ++i) {
                if ((line & planes[i]) == line && (mask & (1 << i))) {
                    line ^= endpoints;
                    ++exchanged;
                    break;
                }
            }
        }
        result.lines.push_back(line);
    }
    // Each selected plane has three other lines through each endpoint.
    assert(exchanged == 6 * std::popcount(unsigned(mask)));
    return result;
}

bool has_edge(const Graph& graph) {
    return std::any_of(graph.begin(), graph.end(), [](const auto& row) { return !row.empty(); });
}

bool exclude(const Design& design) {
    auto [a, b, c] = choose_roots(design, 4);
    assert(a == 12 && b == 14 && c == 19);
    std::cout << "roots " << a << ' ' << b << ' ' << c << std::endl;
    const auto A = enumerate(design, a, 12);
    const auto B = enumerate(design, b, 12);
    const auto C = enumerate(design, c, 12);
    if (A.resolutions.empty() || B.resolutions.empty() || C.resolutions.empty()) {
        std::cout << "excluded by empty resolution domain" << std::endl;
        return true;
    }
    const auto ab = edges(A, B, false);
    const auto ac = edges(A, C, false);
    const auto bc = edges(B, C, false);
    if (!has_edge(ab) || !has_edge(ac) || !has_edge(bc)) {
        std::cout << "excluded by empty pair relation" << std::endl;
        return true;
    }
    const auto count = triangles(ab, ac, bc);
    std::cout << "triangles " << count << std::endl;
    return count == 0;
}

int main() {
    Geometry space = lexicographic_space();
    constexpr int x = 0;
    constexpr int y = 10;
    assert((coordinates(space.points[x]) == Point{0, 0, 0, 1}));
    assert((coordinates(space.points[y]) == Point{0, 1, 2, 0}));
    const auto planes = swap_planes(space, x, y);
    Mask removed = 0;
    for (int i : {1, 2, 4, 6, 8, 9, 12, 13, 24, 32}) removed |= bit(i);
    const Mask endpoints = bit(x) | bit(y);
    assert(!(removed & endpoints));
    int excluded = 0;
    for (int mask = 0; mask < 8; ++mask) {
        std::cout << "swap mask " << mask << std::endl;
        Geometry twisted = swap_endpoints(space, endpoints, planes, mask);
        Design design = restrict(twisted, removed, 12);
        bool impossible = exclude(design);
        std::cout << (impossible ? "excluded" : "unresolved") << std::endl;
        excluded += impossible;
    }
    std::cout << "excluded " << excluded << " of 8" << std::endl;
    return excluded == 8 ? 0 : 1;
}
