// Independent PGL(4,3) orbit-mass and distinctness certifier for PG(3,3) subsets.
// Zero external dependencies (no nauty). Assertions must remain enabled.

#ifdef NDEBUG
#error "enable assertions"
#endif

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace {

constexpr uint64_t PGL43_ORDER = 12130560ULL; // (80 * 78 * 72 * 54) / 2
constexpr uint64_t FULL40_MASK = (uint64_t{1} << 40) - 1;

constexpr uint64_t bit40(int i) {
    assert(0 <= i && i < 40);
    return uint64_t{1} << i;
}

uint64_t binom40(int k) {
    assert(0 <= k && k <= 40);
    static uint64_t C[41][41] = {};
    if (C[0][0] == 0) {
        for (int n = 0; n <= 40; ++n) {
            C[n][0] = C[n][n] = 1;
            for (int r = 1; r < n; ++r) {
                C[n][r] = C[n - 1][r - 1] + C[n - 1][r];
            }
        }
    }
    return C[40][k];
}

struct PG33 {
    std::array<std::array<int, 4>, 40> V{};
    std::array<uint8_t, 40> pt_to_vec{};
    std::array<int8_t, 81> vec_to_pt{};
    std::array<std::array<uint8_t, 81>, 81> add3{};
    std::array<uint8_t, 81> neg3{};

    std::vector<uint64_t> lines;
    std::unordered_set<uint64_t> line_set;
    std::vector<uint64_t> planes;

    std::array<std::array<int16_t, 40>, 40> line_id{};
    std::array<std::array<uint64_t, 40>, 40> line_mask{};
    std::array<std::array<uint64_t, 40>, 130> plane_of_line_pt{};

    std::array<std::array<uint64_t, 13>, 40> pt_line_masks{};
    std::array<std::array<std::array<uint8_t, 3>, 13>, 40> pt_line_others{};
    std::array<std::array<uint64_t, 13>, 40> pt_plane_masks{};

    PG33() {
        vec_to_pt.fill(-1);
        int idx = 0;
        for (int code = 1; code < 81; ++code) {
            std::array<int, 4> x{code / 27, (code / 9) % 3, (code / 3) % 3, code % 3};
            int first_nz = 0;
            for (int v : x) {
                if (v != 0) {
                    first_nz = v;
                    break;
                }
            }
            if (first_nz == 1) {
                V[idx] = x;
                pt_to_vec[idx] = static_cast<uint8_t>(code);
                int neg_code = 27 * ((2 * x[0]) % 3) + 9 * ((2 * x[1]) % 3) +
                               3 * ((2 * x[2]) % 3) + ((2 * x[3]) % 3);
                assert(vec_to_pt[code] == -1 && vec_to_pt[neg_code] == -1);
                vec_to_pt[code] = static_cast<int8_t>(idx);
                vec_to_pt[neg_code] = static_cast<int8_t>(idx);
                ++idx;
            }
        }
        assert(idx == 40);
        assert(vec_to_pt[0] == -1);
        for (int c = 1; c < 81; ++c) {
            assert(vec_to_pt[c] >= 0 && vec_to_pt[c] < 40);
        }

        // Exact F_3^4 addition and negation tables.
        for (int u = 0; u < 81; ++u) {
            int u0 = u / 27, u1 = (u / 9) % 3, u2 = (u / 3) % 3, u3 = u % 3;
            neg3[u] = static_cast<uint8_t>(
                27 * ((3 - u0) % 3) + 9 * ((3 - u1) % 3) + 3 * ((3 - u2) % 3) + ((3 - u3) % 3));
            for (int v = 0; v < 81; ++v) {
                int v0 = v / 27, v1 = (v / 9) % 3, v2 = (v / 3) % 3, v3 = v % 3;
                add3[u][v] = static_cast<uint8_t>(
                    27 * ((u0 + v0) % 3) + 9 * ((u1 + v1) % 3) +
                    3 * ((u2 + v2) % 3) + ((u3 + v3) % 3));
            }
        }
        for (int u = 0; u < 81; ++u) {
            assert(add3[u][neg3[u]] == 0);
            if (u > 0) assert(vec_to_pt[neg3[u]] == vec_to_pt[u]);
        }

        // Construct all 130 lines from pairs of distinct points.
        for (int p = 0; p < 40; ++p) {
            line_id[p].fill(-1);
            line_mask[p].fill(0);
        }
        for (int p = 0; p < 40; ++p) {
            for (int q = p + 1; q < 40; ++q) {
                uint8_t vp = pt_to_vec[p], vq = pt_to_vec[q];
                int r1 = vec_to_pt[add3[vp][vq]];
                int r2 = vec_to_pt[add3[vp][neg3[vq]]];
                uint64_t m = bit40(p) | bit40(q) | bit40(r1) | bit40(r2);
                assert(std::popcount(m) == 4);
                if (line_set.insert(m).second) {
                    lines.push_back(m);
                }
            }
        }
        std::sort(lines.begin(), lines.end());
        assert(lines.size() == 130);

        for (int lid = 0; lid < 130; ++lid) {
            uint64_t lm = lines[lid];
            int pts[4];
            int c = 0;
            for (uint64_t t = lm; t; t &= t - 1) pts[c++] = std::countr_zero(t);
            assert(c == 4);
            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < 4; ++j) {
                    if (i == j) continue;
                    assert(line_id[pts[i]][pts[j]] == -1);
                    line_id[pts[i]][pts[j]] = static_cast<int16_t>(lid);
                    line_mask[pts[i]][pts[j]] = lm;
                }
            }
        }
        for (int p = 0; p < 40; ++p) {
            for (int q = 0; q < 40; ++q) {
                assert((p == q) == (line_id[p][q] == -1));
            }
        }

        // Incident lines per point.
        for (int p = 0; p < 40; ++p) {
            int deg = 0;
            for (int lid = 0; lid < 130; ++lid) {
                uint64_t lm = lines[lid];
                if (lm & bit40(p)) {
                    pt_line_masks[p][deg] = lm;
                    uint64_t others = lm ^ bit40(p);
                    int oi = 0;
                    for (uint64_t t = others; t; t &= t - 1) {
                        pt_line_others[p][deg][oi++] = static_cast<uint8_t>(std::countr_zero(t));
                    }
                    assert(oi == 3);
                    ++deg;
                }
            }
            assert(deg == 13);
        }

        // Construct all 40 planes as kernels of nonzero linear forms.
        planes.resize(40, 0);
        for (int u = 0; u < 40; ++u) {
            uint64_t pm = 0;
            for (int p = 0; p < 40; ++p) {
                int dot = (V[u][0] * V[p][0] + V[u][1] * V[p][1] +
                           V[u][2] * V[p][2] + V[u][3] * V[p][3]) % 3;
                if (dot == 0) pm |= bit40(p);
            }
            assert(std::popcount(pm) == 13);
            planes[u] = pm;
        }
        // Check pairwise intersections of distinct planes match the 130 lines.
        std::unordered_set<uint64_t> plane_intersections;
        for (int i = 0; i < 40; ++i) {
            for (int j = i + 1; j < 40; ++j) {
                assert(planes[i] != planes[j]);
                uint64_t inter = planes[i] & planes[j];
                assert(line_set.contains(inter));
                plane_intersections.insert(inter);
            }
        }
        assert(plane_intersections.size() == 130);

        for (int p = 0; p < 40; ++p) {
            int deg = 0;
            for (int u = 0; u < 40; ++u) {
                if (planes[u] & bit40(p)) {
                    pt_plane_masks[p][deg++] = planes[u];
                }
            }
            assert(deg == 13);
        }

        // Unique plane spanned by (line, off-line point).
        for (int lid = 0; lid < 130; ++lid) {
            plane_of_line_pt[lid].fill(0);
            uint64_t lm = lines[lid];
            for (int r = 0; r < 40; ++r) {
                if (lm & bit40(r)) continue;
                uint64_t found = 0;
                int hits = 0;
                for (uint64_t pm : planes) {
                    if ((pm & lm) == lm && (pm & bit40(r))) {
                        found = pm;
                        ++hits;
                    }
                }
                assert(hits == 1);
                plane_of_line_pt[lid][r] = found;
            }
        }
    }

    // Direct count of ordered linearly independent 4-tuples of points in PG(3,3).
    void verify_pgl_order() const {
        uint64_t ordered_bases = 0;
        for (int w0 = 0; w0 < 40; ++w0) {
            for (int w1 = 0; w1 < 40; ++w1) {
                if (w1 == w0) continue;
                uint64_t lm = line_mask[w0][w1];
                int lid = line_id[w0][w1];
                for (int w2 = 0; w2 < 40; ++w2) {
                    if (lm & bit40(w2)) continue;
                    uint64_t pm = plane_of_line_pt[lid][w2];
                    assert(std::popcount(pm) == 13);
                    ordered_bases += static_cast<uint64_t>(40 - std::popcount(pm));
                }
            }
        }
        assert(ordered_bases == 40ULL * 39ULL * 36ULL * 27ULL);
        assert(ordered_bases == 1516320ULL);
        assert(ordered_bases * 8ULL == PGL43_ORDER);
    }

    bool verify_collineation(const std::array<uint8_t, 40>& perm) const {
        uint64_t seen = 0;
        for (int p = 0; p < 40; ++p) {
            if (perm[p] >= 40) return false;
            seen |= bit40(perm[p]);
        }
        if (seen != FULL40_MASK) return false;
        for (uint64_t lm : lines) {
            uint64_t img = 0;
            for (uint64_t t = lm; t; t &= t - 1) {
                img |= bit40(perm[std::countr_zero(t)]);
            }
            if (!line_set.contains(img)) return false;
        }
        return true;
    }
};

struct Coloring {
    std::array<uint8_t, 40> col{};
    int num_colors = 0;
    std::array<uint64_t, 40> class_mask{};
    std::array<uint8_t, 40> class_size{};
    std::vector<uint32_t> sig; // Exact canonical PGL(4,3)-invariant signature.
    int rounds = 0;
};

// max_refine_rounds: -1 = refine to stabilization; 0 = Round-0 line/plane features only.
Coloring compute_coloring(const PG33& G, uint64_t X, bool use_features = true, int max_refine_rounds = -1) {
    Coloring C;
    if (!use_features) {
        // Minimal 2-color invariant (membership in X only), for cross-checking.
        std::array<uint8_t, 40> raw{};
        std::vector<uint8_t> uniq;
        for (int p = 0; p < 40; ++p) {
            raw[p] = static_cast<uint8_t>((X >> p) & 1ULL);
            uniq.push_back(raw[p]);
        }
        std::sort(uniq.begin(), uniq.end());
        uniq.erase(std::unique(uniq.begin(), uniq.end()), uniq.end());
        C.num_colors = static_cast<int>(uniq.size());
        for (int p = 0; p < 40; ++p) {
            uint8_t cid = static_cast<uint8_t>(
                std::lower_bound(uniq.begin(), uniq.end(), raw[p]) - uniq.begin());
            C.col[p] = cid;
            C.class_mask[cid] |= bit40(p);
            C.class_size[cid]++;
        }
        C.sig.push_back(static_cast<uint32_t>(std::popcount(X)));
        return C;
    }

    // Round 0: membership + multiset of incident line intersection sizes + incident plane sizes.
    using Feat0 = std::array<uint8_t, 19>;
    std::array<Feat0, 40> f0{};
    std::vector<Feat0> u0;
    u0.reserve(40);
    for (int p = 0; p < 40; ++p) {
        Feat0 f{};
        f[0] = static_cast<uint8_t>((X >> p) & 1ULL);
        for (int i = 0; i < 13; ++i) {
            int sz = std::popcount(G.pt_line_masks[p][i] & X);
            assert(0 <= sz && sz <= 4);
            f[1 + sz]++;
        }
        for (int i = 0; i < 13; ++i) {
            f[6 + i] = static_cast<uint8_t>(std::popcount(G.pt_plane_masks[p][i] & X));
        }
        std::sort(f.begin() + 6, f.end());
        f0[p] = f;
        u0.push_back(f);
    }
    std::sort(u0.begin(), u0.end());
    u0.erase(std::unique(u0.begin(), u0.end()), u0.end());

    C.num_colors = static_cast<int>(u0.size());
    std::array<uint8_t, 40> cnt0{};
    for (int p = 0; p < 40; ++p) {
        uint8_t cid = static_cast<uint8_t>(
            std::lower_bound(u0.begin(), u0.end(), f0[p]) - u0.begin());
        C.col[p] = cid;
        cnt0[cid]++;
    }
    C.sig.push_back(static_cast<uint32_t>(u0.size()));
    for (size_t c = 0; c < u0.size(); ++c) {
        C.sig.push_back(cnt0[c]);
        for (uint8_t v : u0[c]) C.sig.push_back(v);
    }

    // Line-grouped neighbor-color refinement until partition stabilizes (or round limit).
    using FeatT = std::array<uint32_t, 14>;
    std::array<FeatT, 40> ft{};
    std::vector<FeatT> ut;
    ut.reserve(40);
    while (max_refine_rounds < 0 || C.rounds < max_refine_rounds) {
        ++C.rounds;
        ut.clear();
        for (int p = 0; p < 40; ++p) {
            FeatT f{};
            f[0] = C.col[p];
            for (int i = 0; i < 13; ++i) {
                uint32_t a = C.col[G.pt_line_others[p][i][0]];
                uint32_t b = C.col[G.pt_line_others[p][i][1]];
                uint32_t c = C.col[G.pt_line_others[p][i][2]];
                if (a > b) std::swap(a, b);
                if (b > c) std::swap(b, c);
                if (a > b) std::swap(a, b);
                f[1 + i] = (a << 12) | (b << 6) | c;
            }
            std::sort(f.begin() + 1, f.end());
            ft[p] = f;
            ut.push_back(f);
        }
        std::sort(ut.begin(), ut.end());
        ut.erase(std::unique(ut.begin(), ut.end()), ut.end());

        std::array<uint8_t, 40> new_col{};
        std::array<uint8_t, 40> cnt{};
        for (int p = 0; p < 40; ++p) {
            uint8_t cid = static_cast<uint8_t>(
                std::lower_bound(ut.begin(), ut.end(), ft[p]) - ut.begin());
            new_col[p] = cid;
            cnt[cid]++;
        }
        C.sig.push_back(static_cast<uint32_t>(ut.size()));
        for (size_t c = 0; c < ut.size(); ++c) {
            C.sig.push_back(cnt[c]);
            for (uint32_t v : ut[c]) C.sig.push_back(v);
        }
        assert(static_cast<int>(ut.size()) >= C.num_colors);
        bool grew = static_cast<int>(ut.size()) > C.num_colors;
        C.col = new_col;
        C.num_colors = static_cast<int>(ut.size());
        if (!grew) break;
    }

    for (int p = 0; p < 40; ++p) {
        uint8_t cid = C.col[p];
        C.class_mask[cid] |= bit40(p);
        C.class_size[cid]++;
    }
    // Every color class must be monochromatic with respect to membership in X.
    for (int c = 0; c < C.num_colors; ++c) {
        uint64_t m = C.class_mask[c];
        assert((m & X) == 0 || (m & X) == m);
    }
    return C;
}

struct BasisPlan {
    std::array<int, 4> b{};
    std::array<uint8_t, 4> b_col{};
    uint8_t b01_plus_col = 0;
    uint8_t b01_minus_col = 0;
    int b01_plus_pt = -1;
    int b02_plus_pt = -1;
    int b03_plus_pt = -1;
    std::array<uint8_t, 9> plane_req_col{}; // indexed by t = 3*a0 + a1 for t = 1..8 (a2 = 1)

    // Off-plane points belonging to X1: normalized basis coord a3 = 1 and span2 index s2 in 0..26.
    std::array<uint8_t, 40> x_off_s2{};
    int n_x_off = 0;

    // Exact basis expansion of every point p in 0..39 for full permutation reconstruction.
    std::array<uint8_t, 40> pt_s2{};
    std::array<uint8_t, 40> pt_a3{};
};

BasisPlan build_basis_plan(const PG33& G, uint64_t X, const Coloring& C) {
    BasisPlan P;
    std::vector<int> ord(C.num_colors);
    for (int i = 0; i < C.num_colors; ++i) ord[i] = i;
    std::sort(ord.begin(), ord.end(), [&](int a, int b) {
        return C.class_size[a] != C.class_size[b] ? C.class_size[a] < C.class_size[b] : a < b;
    });

    auto pick_first = [&](uint64_t forbidden) -> int {
        for (int c : ord) {
            uint64_t avail = C.class_mask[c] & ~forbidden;
            if (avail) return std::countr_zero(avail);
        }
        assert(false && "PG(3,3) basis selection failed");
        return -1;
    };

    P.b[0] = pick_first(0);
    P.b[1] = pick_first(bit40(P.b[0]));
    uint64_t lm = G.line_mask[P.b[0]][P.b[1]];
    P.b[2] = pick_first(lm);
    uint64_t pm = G.plane_of_line_pt[G.line_id[P.b[0]][P.b[1]]][P.b[2]];
    P.b[3] = pick_first(pm);

    for (int j = 0; j < 4; ++j) P.b_col[j] = C.col[P.b[j]];

    // Enumerate all 81 linear combinations a0*vb0 + a1*vb1 + a2*vb2 + a3*vb3.
    uint8_t vb0 = G.pt_to_vec[P.b[0]];
    uint8_t vb1 = G.pt_to_vec[P.b[1]];
    uint8_t vb2 = G.pt_to_vec[P.b[2]];
    uint8_t vb3 = G.pt_to_vec[P.b[3]];

    std::array<uint8_t, 9> s1{};
    s1[0] = 0;
    s1[1] = vb1;
    s1[2] = G.neg3[vb1];
    s1[3] = vb0;
    s1[4] = G.add3[vb0][vb1];
    s1[5] = G.add3[vb0][G.neg3[vb1]];
    s1[6] = G.neg3[vb0];
    s1[7] = G.neg3[s1[5]];
    s1[8] = G.neg3[s1[4]];

    P.b01_plus_pt = G.vec_to_pt[s1[4]];
    P.b01_plus_col = C.col[P.b01_plus_pt];
    P.b01_minus_col = C.col[G.vec_to_pt[s1[5]]];
    P.b02_plus_pt = G.vec_to_pt[G.add3[vb0][vb2]];
    P.b03_plus_pt = G.vec_to_pt[G.add3[vb0][vb3]];

    std::array<uint8_t, 27> s2{};
    uint8_t neg_vb2 = G.neg3[vb2];
    for (int t = 0; t < 9; ++t) {
        s2[3 * t + 0] = s1[t];
        s2[3 * t + 1] = G.add3[s1[t]][vb2];
        s2[3 * t + 2] = G.add3[s1[t]][neg_vb2];
    }
    for (int t = 1; t < 9; ++t) {
        P.plane_req_col[t] = C.col[G.vec_to_pt[s2[3 * t + 1]]];
    }

    // Verify full span of all 81 vectors (proves linear independence directly).
    std::array<bool, 81> hit_vec{};
    uint8_t neg_vb3 = G.neg3[vb3];
    for (int idx = 0; idx < 27; ++idx) {
        hit_vec[s2[idx]] = true;
        hit_vec[G.add3[s2[idx]][vb3]] = true;
        hit_vec[G.add3[s2[idx]][neg_vb3]] = true;
    }
    for (int v = 0; v < 81; ++v) assert(hit_vec[v]);

    // Record exact coordinates for all 40 points.
    uint64_t covered = 0;
    auto record_plane_pt = [&](int s2_idx) {
        int p = G.vec_to_pt[s2[s2_idx]];
        assert(p >= 0 && !(covered & bit40(p)));
        covered |= bit40(p);
        P.pt_s2[p] = static_cast<uint8_t>(s2_idx);
        P.pt_a3[p] = 0;
    };
    record_plane_pt(3 * 3 + 0); // b0: (1,0,0)
    record_plane_pt(3 * 1 + 0); // b1: (0,1,0)
    record_plane_pt(3 * 4 + 0); // b0+b1: (1,1,0)
    record_plane_pt(3 * 5 + 0); // b0+2*b1: (1,2,0)
    for (int t = 0; t < 9; ++t) {
        record_plane_pt(3 * t + 1); // a2 = 1
    }
    assert(covered == pm);

    // The 27 points off span(b0, b1, b2) (all normalized with a3 = 1):
    P.n_x_off = 0;
    for (int idx = 0; idx < 27; ++idx) {
        int p = G.vec_to_pt[G.add3[s2[idx]][vb3]];
        assert(p >= 0 && !(covered & bit40(p)));
        covered |= bit40(p);
        P.pt_s2[p] = static_cast<uint8_t>(idx);
        P.pt_a3[p] = 1;
        if (X & bit40(p)) {
            P.x_off_s2[P.n_x_off++] = static_cast<uint8_t>(idx);
        }
    }
    assert(covered == FULL40_MASK);
    return P;
}

uint64_t count_pgl_maps(
    const PG33& G,
    uint64_t X1,
    const Coloring& C1,
    const BasisPlan& P,
    uint64_t X2,
    const Coloring& C2,
    bool stop_at_first,
    std::array<uint8_t, 40>* witness_perm = nullptr,
    bool verify_all_collineations = true) {

    assert(C1.num_colors == C2.num_colors);
    assert(std::popcount(X1) == std::popcount(X2));

    const uint64_t mask0 = C2.class_mask[P.b_col[0]];
    const uint64_t mask1 = C2.class_mask[P.b_col[1]];
    const uint64_t mask2 = C2.class_mask[P.b_col[2]];
    const uint64_t mask3 = C2.class_mask[P.b_col[3]];

    uint64_t count = 0;
    std::array<uint8_t, 9> span1{};
    std::array<uint8_t, 27> span2{};

    for (uint64_t m0 = mask0; m0; m0 &= m0 - 1) {
        int w0 = std::countr_zero(m0);
        uint8_t u0 = G.pt_to_vec[w0];
        uint8_t neg_u0 = G.neg3[u0];
        span1[0] = 0;
        span1[3] = u0;
        span1[6] = neg_u0;

        for (uint64_t m1 = mask1 & ~bit40(w0); m1; m1 &= m1 - 1) {
            int w1 = std::countr_zero(m1);
            uint8_t vw1 = G.pt_to_vec[w1];
            uint64_t lm = G.line_mask[w0][w1];
            int lid = G.line_id[w0][w1];
            uint64_t cand2 = mask2 & ~lm;
            if (!cand2) continue;

            for (int s1 = 0; s1 < 2; ++s1) {
                uint8_t u1 = s1 == 0 ? vw1 : G.neg3[vw1];
                uint8_t neg_u1 = G.neg3[u1];
                uint8_t v01p = G.add3[u0][u1];
                uint8_t v01m = G.add3[u0][neg_u1];
                if (C2.col[G.vec_to_pt[v01p]] != P.b01_plus_col) continue;
                if (C2.col[G.vec_to_pt[v01m]] != P.b01_minus_col) continue;

                span1[1] = u1;
                span1[2] = neg_u1;
                span1[4] = v01p;
                span1[5] = v01m;
                span1[7] = G.neg3[v01m];
                span1[8] = G.neg3[v01p];

                for (uint64_t m2 = cand2; m2; m2 &= m2 - 1) {
                    int w2 = std::countr_zero(m2);
                    uint64_t pm = G.plane_of_line_pt[lid][w2];
                    uint64_t cand3 = mask3 & ~pm;
                    if (!cand3) continue;
                    uint8_t vw2 = G.pt_to_vec[w2];

                    for (int s2 = 0; s2 < 2; ++s2) {
                        uint8_t u2 = s2 == 0 ? vw2 : G.neg3[vw2];
                        bool plane_ok = true;
                        for (int t = 1; t < 9; ++t) {
                            uint8_t v = G.add3[span1[t]][u2];
                            if (C2.col[G.vec_to_pt[v]] != P.plane_req_col[t]) {
                                plane_ok = false;
                                break;
                            }
                            span2[3 * t + 1] = v;
                        }
                        if (!plane_ok) continue;

                        uint8_t neg_u2 = G.neg3[u2];
                        span2[0] = 0;
                        span2[1] = u2;
                        span2[2] = neg_u2;
                        for (int t = 1; t < 9; ++t) {
                            span2[3 * t + 0] = span1[t];
                            span2[3 * t + 2] = G.add3[span1[t]][neg_u2];
                        }

                        for (uint64_t m3 = cand3; m3; m3 &= m3 - 1) {
                            int w3 = std::countr_zero(m3);
                            uint8_t vw3 = G.pt_to_vec[w3];
                            for (int s3 = 0; s3 < 2; ++s3) {
                                uint8_t u3 = s3 == 0 ? vw3 : G.neg3[vw3];
                                bool ok = true;
                                for (int i = 0; i < P.n_x_off; ++i) {
                                    uint8_t v = G.add3[span2[P.x_off_s2[i]]][u3];
                                    if (!((X2 >> G.vec_to_pt[v]) & 1ULL)) {
                                        ok = false;
                                        break;
                                    }
                                }
                                if (!ok) continue;
                                ++count;

                                // Reconstruct full 40-point permutation and verify exact image & collineation.
                                std::array<uint8_t, 40> perm{};
                                uint64_t img_x = 0;
                                for (int p = 0; p < 40; ++p) {
                                    uint8_t v = P.pt_a3[p] ? G.add3[span2[P.pt_s2[p]]][u3] : span2[P.pt_s2[p]];
                                    int q = G.vec_to_pt[v];
                                    assert(q >= 0);
                                    perm[p] = static_cast<uint8_t>(q);
                                    if (X1 & bit40(p)) img_x |= bit40(q);
                                }
                                assert(img_x == X2);
                                // Verify basis + sign coordinates are uniquely realized by perm.
                                assert(perm[P.b[0]] == w0 && perm[P.b[1]] == w1 &&
                                       perm[P.b[2]] == w2 && perm[P.b[3]] == w3);
                                assert(perm[P.b01_plus_pt] == G.vec_to_pt[G.add3[u0][u1]]);
                                assert(perm[P.b02_plus_pt] == G.vec_to_pt[G.add3[u0][u2]]);
                                assert(perm[P.b03_plus_pt] == G.vec_to_pt[G.add3[u0][u3]]);
                                if (verify_all_collineations || stop_at_first) {
                                    assert(G.verify_collineation(perm));
                                }
                                if (witness_perm && count == 1) {
                                    *witness_perm = perm;
                                }
                                if (stop_at_first) return count;
                            }
                        }
                    }
                }
            }
        }
    }
    return count;
}

std::string u128_to_string(__uint128_t x) {
    if (x == 0) return "0";
    std::string s;
    while (x > 0) {
        s.push_back(static_cast<char>('0' + static_cast<int>(x % 10)));
        x /= 10;
    }
    std::reverse(s.begin(), s.end());
    return s;
}

void run_self_tests(const PG33& G) {
    G.verify_pgl_order();

    struct Known {
        const char* name;
        uint64_t mask;
        uint64_t expected_stab;
    };
    const uint64_t line0 = G.lines[0];
    const uint64_t plane0 = G.planes[0];
    const uint64_t tetra = bit40(0) | bit40(1) | bit40(4) | bit40(13);
    const std::vector<Known> knowns = {
        {"single_point", bit40(0), PGL43_ORDER / 40ULL},
        {"point_pair", bit40(0) | bit40(1), PGL43_ORDER / binom40(2)},
        {"line", line0, PGL43_ORDER / 130ULL},
        {"tetrahedron", tetra, 192ULL},
        {"plane", plane0, PGL43_ORDER / 40ULL},
        {"plane_minus_1", plane0 ^ bit40(std::countr_zero(plane0)), PGL43_ORDER / (40ULL * 13ULL)},
    };
    for (const auto& tc : knowns) {
        Coloring cr = compute_coloring(G, tc.mask, true, -1);
        BasisPlan pr = build_basis_plan(G, tc.mask, cr);
        uint64_t sr = count_pgl_maps(G, tc.mask, cr, pr, tc.mask, cr, false);
        assert(sr == tc.expected_stab);

        Coloring cu = compute_coloring(G, tc.mask, false, -1);
        BasisPlan pu = build_basis_plan(G, tc.mask, cu);
        uint64_t su = count_pgl_maps(G, tc.mask, cu, pu, tc.mask, cu, false);
        assert(su == tc.expected_stab);
    }

    // Explicit invertible linear map over F_3: (a,b,c,d) -> (a+b, b+c, c+d, a+2d), det = 1 (mod 3).
    std::array<uint8_t, 40> gmap{};
    for (int p = 0; p < 40; ++p) {
        const auto& v = G.V[p];
        int w0 = (v[0] + v[1]) % 3;
        int w1 = (v[1] + v[2]) % 3;
        int w2 = (v[2] + v[3]) % 3;
        int w3 = (v[0] + 2 * v[3]) % 3;
        int code = 27 * w0 + 9 * w1 + 3 * w2 + w3;
        assert(code > 0);
        gmap[p] = static_cast<uint8_t>(G.vec_to_pt[code]);
    }
    assert(G.verify_collineation(gmap));
    uint64_t sample = 209871159ULL;
    assert(std::popcount(sample) == 12);
    uint64_t img = 0;
    for (uint64_t t = sample; t; t &= t - 1) img |= bit40(gmap[std::countr_zero(t)]);
    assert(img != sample && std::popcount(img) == 12);
    Coloring c1 = compute_coloring(G, sample, true, -1);
    Coloring c2 = compute_coloring(G, img, true, -1);
    assert(c1.sig == c2.sig);
    BasisPlan p1 = build_basis_plan(G, sample, c1);
    std::array<uint8_t, 40> wit{};
    uint64_t iso = count_pgl_maps(G, sample, c1, p1, img, c2, true, &wit);
    assert(iso == 1);
    assert(G.verify_collineation(wit));
    uint64_t check_img = 0;
    for (uint64_t t = sample; t; t &= t - 1) check_img |= bit40(wit[std::countr_zero(t)]);
    assert(check_img == img);
    std::cerr << "self_test PASS (PGL43_ORDER=12130560, 6 known stabilizers, collineation isomorphism)\n";
}

} // namespace

int main(int argc, char** argv) {
    int k_min = 0;
    int k_max = 40;
    int check_unrefined = 0;
    int max_refine_rounds = -1;
    bool self_test = false;
    std::string input_path;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--k-min" && i + 1 < argc) {
            k_min = std::stoi(argv[++i]);
        } else if (arg == "--k-max" && i + 1 < argc) {
            k_max = std::stoi(argv[++i]);
        } else if (arg == "--check-unrefined" && i + 1 < argc) {
            check_unrefined = std::stoi(argv[++i]);
        } else if (arg == "--max-refine-rounds" && i + 1 < argc) {
            max_refine_rounds = std::stoi(argv[++i]);
        } else if (arg == "--self-test") {
            self_test = true;
        } else if (arg.rfind("--", 0) == 0) {
            std::cerr << "Unknown option: " << arg << "\n";
            return 2;
        } else if (input_path.empty()) {
            input_path = arg;
        } else {
            std::cerr << "Unexpected argument: " << arg << "\n";
            return 2;
        }
    }

    const PG33 G;
    if (self_test) {
        run_self_tests(G);
        if (input_path.empty()) return 0;
    }
    if (input_path.empty()) {
        std::cerr << "Usage: pgl_mass [--k-min A] [--k-max B] [--check-unrefined N] [--max-refine-rounds R] [--self-test] <file|->\n";
        return 2;
    }

    std::ifstream fin;
    std::istream* in = &std::cin;
    if (input_path != "-") {
        fin.open(input_path);
        if (!fin) {
            std::cerr << "ERROR: cannot open input file: " << input_path << "\n";
            return 2;
        }
        in = &fin;
    }

    std::map<int, std::vector<uint64_t>> by_k;
    std::string line;
    size_t line_no = 0;
    while (std::getline(*in, line)) {
        ++line_no;
        std::istringstream iss(line);
        int k = -1;
        uint64_t mask = 0;
        std::string extra;
        if (!(iss >> k >> mask) || (iss >> extra)) {
            std::cerr << "FAIL parse error at line " << line_no << ": " << line << "\n";
            return 1;
        }
        if (k < 0 || k > 40) {
            std::cerr << "FAIL invalid k=" << k << " at line " << line_no << "\n";
            return 1;
        }
        if ((mask & ~FULL40_MASK) != 0) {
            std::cerr << "FAIL mask out of 40-bit range at line " << line_no << ": " << mask << "\n";
            return 1;
        }
        if (std::popcount(mask) != k) {
            std::cerr << "FAIL popcount mismatch at line " << line_no << ": k=" << k
                      << " popcount=" << std::popcount(mask) << " mask=" << mask << "\n";
            return 1;
        }
        if (k >= k_min && k <= k_max) {
            by_k[k].push_back(mask);
        }
    }

    if (by_k.empty()) {
        std::cerr << "FAIL no records found in range [" << k_min << ", " << k_max << "]\n";
        return 1;
    }

    std::cout << "k\treps\tsig_buckets\tsame_sig_pairs\tmin_stab\tmax_stab\tsum_stab\tmass_sum\tbinom_40_k\tunrefined_checked\tstatus\telapsed_s\n";

    bool all_ok = true;
    for (const auto& [k, masks] : by_k) {
        auto t0 = std::chrono::steady_clock::now();
        const size_t n = masks.size();

        // Check for identical duplicate masks first.
        {
            std::unordered_set<uint64_t> seen;
            seen.reserve(n * 2);
            for (size_t i = 0; i < n; ++i) {
                if (!seen.insert(masks[i]).second) {
                    std::cerr << "FAIL k=" << k << " duplicate identical mask " << masks[i] << "\n";
                    return 1;
                }
            }
        }

        // Compute exact PGL(4,3)-invariant colorings and group by exact signature.
        std::vector<Coloring> cols(n);
        std::map<std::vector<uint32_t>, std::vector<size_t>> buckets;
        for (size_t i = 0; i < n; ++i) {
            cols[i] = compute_coloring(G, masks[i], true, max_refine_rounds);
            buckets[cols[i].sig].push_back(i);
        }

        // Distinctness check: compare every pair within each signature bucket.
        uint64_t same_sig_pairs = 0;
        std::vector<BasisPlan> plans(n);
        std::vector<bool> has_plan(n, false);
        for (const auto& [sig, members] : buckets) {
            for (size_t a = 0; a < members.size(); ++a) {
                size_t i = members[a];
                if (!has_plan[i]) {
                    plans[i] = build_basis_plan(G, masks[i], cols[i]);
                    has_plan[i] = true;
                }
                for (size_t b = a + 1; b < members.size(); ++b) {
                    size_t j = members[b];
                    ++same_sig_pairs;
                    std::array<uint8_t, 40> wit{};
                    uint64_t iso = count_pgl_maps(G, masks[i], cols[i], plans[i], masks[j], cols[j], true, &wit);
                    if (iso > 0) {
                        std::cerr << "FAIL k=" << k << " isomorphic distinct representatives: mask1="
                                  << masks[i] << " mask2=" << masks[j] << " perm=";
                        for (int p = 0; p < 40; ++p) {
                            std::cerr << (p ? "," : "") << static_cast<int>(wit[p]);
                        }
                        std::cerr << "\n";
                        return 1;
                    }
                }
            }
        }

        // Exact stabilizer and orbit-mass sum (every counted automorphism collineation-verified).
        uint64_t min_stab = UINT64_MAX;
        uint64_t max_stab = 0;
        uint64_t sum_stab = 0;
        __uint128_t mass_sum = 0;
        size_t max_stab_idx = 0;
        size_t min_col_idx = 0;
        std::vector<uint64_t> stabs(n, 0);

        for (size_t i = 0; i < n; ++i) {
            assert(has_plan[i]);
            uint64_t stab = count_pgl_maps(G, masks[i], cols[i], plans[i], masks[i], cols[i], false, nullptr, true);
            assert(stab >= 1);
            if (PGL43_ORDER % stab != 0) {
                std::cerr << "FAIL k=" << k << " stabilizer " << stab
                          << " does not divide PGL43_ORDER for mask=" << masks[i] << "\n";
                return 1;
            }
            stabs[i] = stab;
            if (stab < min_stab) min_stab = stab;
            if (stab > max_stab) {
                max_stab = stab;
                max_stab_idx = i;
            }
            if (cols[i].num_colors < cols[min_col_idx].num_colors) {
                min_col_idx = i;
            }
            sum_stab += stab;
            mass_sum += static_cast<__uint128_t>(PGL43_ORDER / stab);
        }

        // Optional unrefined (2-color membership-only) cross-check on a sample of subsets.
        int unref_done = 0;
        if (check_unrefined > 0 && n > 0) {
            std::vector<size_t> sample_idxs;
            sample_idxs.push_back(max_stab_idx);
            if (min_col_idx != max_stab_idx) sample_idxs.push_back(min_col_idx);
            size_t step = std::max<size_t>(1, n / static_cast<size_t>(check_unrefined));
            for (size_t i = 0; i < n && static_cast<int>(sample_idxs.size()) < check_unrefined; i += step) {
                if (std::find(sample_idxs.begin(), sample_idxs.end(), i) == sample_idxs.end()) {
                    sample_idxs.push_back(i);
                }
            }
            for (size_t idx : sample_idxs) {
                Coloring cu = compute_coloring(G, masks[idx], false, -1);
                BasisPlan pu = build_basis_plan(G, masks[idx], cu);
                uint64_t su = count_pgl_maps(G, masks[idx], cu, pu, masks[idx], cu, false, nullptr, false);
                if (su != stabs[idx]) {
                    std::cerr << "FAIL k=" << k << " unrefined mismatch for mask=" << masks[idx]
                              << " refined=" << stabs[idx] << " unrefined=" << su << "\n";
                    return 1;
                }
                ++unref_done;
            }
        }

        const uint64_t target = binom40(k);
        const bool ok = (mass_sum == static_cast<__uint128_t>(target));
        auto t1 = std::chrono::steady_clock::now();
        double elapsed = std::chrono::duration<double>(t1 - t0).count();

        std::cout << k << '\t'
                  << n << '\t'
                  << buckets.size() << '\t'
                  << same_sig_pairs << '\t'
                  << min_stab << '\t'
                  << max_stab << '\t'
                  << sum_stab << '\t'
                  << u128_to_string(mass_sum) << '\t'
                  << target << '\t'
                  << unref_done << '\t'
                  << (ok ? "PASS" : "FAIL") << '\t'
                  << std::fixed << std::setprecision(4) << elapsed << '\n' << std::flush;

        if (!ok) {
            std::cerr << "FAIL k=" << k << " mass_sum=" << u128_to_string(mass_sum)
                      << " != C(40," << k << ")=" << target << "\n";
            all_ok = false;
        }
    }

    return all_ok ? 0 : 1;
}
