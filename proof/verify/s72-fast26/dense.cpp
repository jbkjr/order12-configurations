#define main retained_main
#include "../s72-inner26/solve.cpp"
#undef main

#include <iomanip>
#include <numeric>
#include <string>
#ifdef __aarch64__
#include <arm_neon.h>
#endif

namespace tuned {
using Word = std::uint64_t;
using Resolution = std::array<int, 9>;

double cpu(std::clock_t ticks) { return double(ticks) / CLOCKS_PER_SEC; }

int intersect_count(const Word* a, const Word* b, int width) {
#ifdef __aarch64__
    uint16x8_t counts = vdupq_n_u16(0);
    int i = 0;
    for (; i + 1 < width; i += 2) {
        const auto mask = vandq_u64(vld1q_u64(a + i), vld1q_u64(b + i));
        counts = vpadalq_u8(counts, vcntq_u8(vreinterpretq_u8_u64(mask)));
    }
    return vaddlvq_u16(counts) + (i < width ? std::popcount(a[i] & b[i]) : 0);
#else
    int count = 0;
    for (int i = 0; i < width; ++i) {
        count += std::popcount(a[i] & b[i]);
    }
    return count;
#endif
}

struct WideSearch : Search {
    bool search(M left, int depth) {
        if (++nodes > cap) {
            truncated = true;
            return true;
        }
        if (!left || depth == 9) {
            if (!left && depth == 9) {
                solutions.push_back(part);
                return true;
            }
            return false;
        }
        const Word* current = mask[depth].data();
        if (depth == 8) {
            const auto& column = hit[first(left)];
            for (int w = 0; w < width; ++w) {
                for (Word row = current[w] & column[w]; row; row &= row - 1) {
                    const int i = 64 * w + std::countr_zero(row);
                    if (rows[i] == left) {
                        part[8] = ids[i];
                        solutions.push_back(part);
                        return true;
                    }
                }
            }
            return false;
        }
        int best = int(ids.size()) + 1;
        int pivot = -1;
        for (M s = left; s; s &= s - 1) {
            const int name = first(s);
            const int count = intersect_count(current, hit[name].data(), width);
            if (count == 0) {
                return false;
            }
            if (count < best) {
                best = count;
                pivot = name;
                // The unique option is mandatory. A later empty column will
                // still fail the only child, so the remaining scans can wait.
                if (best == 1) {
                    break;
                }
            }
        }
        assert(pivot >= 0);
        const Word* choices = hit[pivot].data();
        Word* next = mask[depth + 1].data();
        for (int w = 0; w < width; ++w) {
            for (Word row = current[w] & choices[w]; row; row &= row - 1) {
                const int i = 64 * w + std::countr_zero(row);
                assert((left & rows[i]) == rows[i]);
                part[depth] = ids[i];
                const Word* drop = bad[i].data();
                for (int a = 0; a < width; ++a) {
                    next[a] = current[a] & ~drop[a];
                }
                if (search(left ^ rows[i], depth + 1)) {
                    return true;
                }
            }
        }
        return false;
    }
};

struct Secondary {
    const Extension& extension;
    const Search& primary;
    const Extension::Root& root;
    const std::vector<int>& primary_local;
    WideSearch search;
    std::vector<int> local;
    std::vector<Word> full;
    std::vector<Word> killers;
    std::vector<Word> seen;
    std::vector<bool> done;
    bool preselect_common;
    bool use_wide;
    std::size_t masks_built = 0;

    Secondary(const Extension& e, const Search& first, const Extension::Root& a,
              const std::vector<int>& indices, bool bridge, bool wide)
        : extension(e), primary(first), root(a), primary_local(indices),
          local(e.rows.size(), -1), done(first.ids.size()), preselect_common(bridge),
          use_wide(wide) {
        search.init(e, a, 1'000'000, 1);
        full = search.mask[0];
        killers.resize(first.ids.size() * search.width);
        seen.resize(search.width);
        for (int i = 0; i < int(search.ids.size()); ++i) {
            local[search.ids[i]] = i;
        }
    }

    const Word* kill(int selected) {
        const int p = primary_local[selected];
        assert(p >= 0 && search.width > 0);
        Word* result = killers.data() + p * search.width;
        if (done[p]) {
            return result;
        }
        std::fill(seen.begin(), seen.end(), Word(0));
        for (M s = extension.rows[selected]; s; s &= s - 1) {
            const Word* same_line = search.hit[first(s)].data();
            for (int w = 0; w < search.width; ++w) {
                const Word incoming = same_line[w];
                result[w] |= seen[w] & incoming;
                seen[w] |= incoming;
            }
        }
        const int same = local[selected];
        if (same >= 0) {
            result[same / 64] &= ~(Word(1) << (same % 64));
        }
        done[p] = true;
        ++masks_built;
        return result;
    }

    bool test(const Resolution& resolution) {
        search.nodes = 0;
        search.truncated = false;
        search.solutions.clear();
        if (search.width == 0) {
            return false;
        }
        auto& allowed = search.mask[0];
        allowed = full;
        int common = -1;
        for (int row : resolution) {
            const auto* drop = kill(row);
            for (int w = 0; w < search.width; ++w) {
                allowed[w] &= ~drop[w];
            }
            if (preselect_common && (extension.rows[row] & bit(root.j))) {
                assert(common < 0);
                common = local[row];
            }
        }
        if (preselect_common) {
            assert(common >= 0);
            if (!(allowed[common / 64] & (Word(1) << (common % 64)))) {
                return false;
            }
            search.part[0] = search.ids[common];
            for (int w = 0; w < search.width; ++w) {
                search.mask[1][w] = allowed[w] & ~search.bad[common][w];
            }
        }
        const int depth = preselect_common ? 1 : 0;
        const M need = preselect_common ? root.need ^ search.rows[common] : root.need;
        if (use_wide) {
            search.search(need, depth);
        } else {
            search.gen(need, depth);
        }
        return search.truncated || !search.solutions.empty();
    }

    void audit() const {
        for (int i = 0; i < int(primary.ids.size()); ++i) {
            if (!done[i]) {
                continue;
            }
            const int a = primary.ids[i];
            for (int j = 0; j < int(search.ids.size()); ++j) {
                const int b = search.ids[j];
                const M both = extension.rows[a] & extension.rows[b];
                const bool conflict = a != b && (both & (both - 1)) != 0;
                const bool removed = (killers[i * search.width + j / 64] >> (j % 64)) & 1;
                assert(removed == conflict);
            }
        }
    }
};

int shared_count(const Extension& e, const Search& first, int anchor) {
    const int name = e.tests[anchor].j;
    int result = 0;
    for (int row : first.ids) {
        result += bool(e.rows[row] & bit(name));
    }
    return result;
}

std::vector<int> order_roots(const Extension& e, const Search& first, const std::vector<int>& local,
                             bool adaptive, bool use_wide) {
    std::vector<int> order(e.tests.size() - 1);
    std::iota(order.begin(), order.end(), 1);
    if (!adaptive || first.solutions.size() < 256 || order.size() < 2) {
        return order;
    }
    const int primary_root = e.tests[0].j;
    std::vector<std::pair<int, int>> disjoint;
    for (int j : order) {
        if (!(e.d[primary_root] & e.d[e.tests[j].j])) {
            disjoint.emplace_back(shared_count(e, first, j), j);
        }
    }
    std::sort(disjoint.begin(), disjoint.end());
    std::vector<int> probes{1, 2};
    for (std::size_t i = 0; i < disjoint.size() && i < 2; ++i) {
        const int j = disjoint[i].second;
        if (std::find(probes.begin(), probes.end(), j) == probes.end()) {
            probes.push_back(j);
        }
    }
    std::uint64_t best_score = std::uint64_t(-1);
    int best = 1;
    for (int j : probes) {
        const auto& root = e.tests[j];
        const bool bridge = !(e.d[primary_root] & e.d[root.j]);
        Secondary scan(e, first, root, local, bridge, use_wide);
        std::uint64_t score = 0;
        for (std::size_t i = 0; i < 128; ++i) {
            const bool compatible = scan.test(first.solutions[i * first.solutions.size() / 128]);
            score += std::uint64_t(scan.search.nodes) * scan.search.width + (compatible ? 2000 : 0);
        }
        if (score < best_score) {
            best_score = score;
            best = j;
        }
    }
    std::rotate(order.begin(), std::find(order.begin(), order.end(), best),
                std::find(order.begin(), order.end(), best) + 1);
    return order;
}

struct Run {
    std::vector<int> alive;
    std::vector<int> counts;
    std::uint64_t secondary_limits = 0;
};

Run retained(const Extension& extension, const Search& primary) {
    Run result;
    result.alive.resize(primary.solutions.size());
    std::iota(result.alive.begin(), result.alive.end(), 0);
    for (std::size_t j = 1; j < extension.tests.size() && !result.alive.empty(); ++j) {
        const auto& anchor = extension.tests[j];
        Search secondary;
        secondary.init(extension, anchor, 1'000'000, 1);
        const auto initial = secondary.mask[0];
        std::vector<int> pass;
        for (int i : result.alive) {
            secondary.mask[0] = initial;
            secondary.truncated = false;
            secondary.nodes = 0;
            secondary.solutions.clear();
            secondary.restrictBy(extension, primary.solutions[i]);
            secondary.gen(anchor.need, 0);
            assert(!secondary.truncated || !secondary.solutions.empty());
            if (!secondary.solutions.empty()) {
                pass.push_back(i);
            }
        }
        result.alive.swap(pass);
        result.counts.push_back(int(result.alive.size()));
    }
    return result;
}

Run solve(const Extension& e, const Search& first, bool adaptive, bool wide, bool audit) {
    Run result;
    result.alive.resize(first.solutions.size());
    std::iota(result.alive.begin(), result.alive.end(), 0);
    std::vector<int> local(e.rows.size(), -1);
    for (int i = 0; i < int(first.ids.size()); ++i) {
        local[first.ids[i]] = i;
    }
    const auto choose = std::clock();
    const auto order = order_roots(e, first, local, adaptive, wide);
    std::cout << " select_cpu=" << cpu(std::clock() - choose);
    for (int j : order) {
        if (result.alive.empty()) {
            break;
        }
        const auto before = std::clock();
        const auto& root = e.tests[j];
        const bool shared = !(e.d[e.tests[0].j] & e.d[root.j]);
        Secondary secondary(e, first, root, local, shared, wide);
        std::vector<int> pass;
        std::uint64_t nodes = 0;
        std::uint64_t unresolved = 0;
        for (int id : result.alive) {
            if (secondary.test(first.solutions[id])) {
                pass.push_back(id);
            }
            nodes += secondary.search.nodes;
            unresolved += secondary.search.truncated && secondary.search.solutions.empty();
        }
        result.secondary_limits += unresolved;
        std::cout << " secondary=" << root.j << ':' << result.alive.size() << "->" << pass.size()
                  << " nodes=" << nodes << " shared=" << shared
                  << " masks=" << secondary.masks_built << " limits=" << unresolved
                  << " cpu=" << cpu(std::clock() - before);
        if (audit) {
            secondary.audit();
        }
        result.alive.swap(pass);
        result.counts.push_back(int(result.alive.size()));
    }
    return result;
}
}

int main(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "Usage: dense wide|cached|pick|pick-retained|audit-wide|audit"
                     " PRIMARY_NODE_CAP WITNESS_ID [WITNESS_ID ...] < input\n";
        return 1;
    }
    const std::string mode = argv[1];
    assert(mode == "cached" || mode == "wide" || mode == "pick" || mode == "pick-retained" ||
           mode == "audit" || mode == "audit-wide");
    const bool adaptive = mode == "pick" || mode == "pick-retained" || mode == "audit";
    const bool wide = mode != "cached" && mode != "pick-retained";
    const bool audit = mode == "audit" || mode == "audit-wide";
    const int cap = std::stoi(argv[2]);
    assert(0 < cap && cap <= 25'000'000);
    controls();
    Design design;
    design.read();
    std::cout << std::fixed << std::setprecision(6);
    int unresolved = 0;
    for (int a = 3; a < argc; ++a) {
        const int index = std::stoi(argv[a]);
        assert(0 <= index && index < int(design.in.size()));
        const auto start = std::clock();
        Extension extension;
        extension.extend(design, index);
        const auto& root = extension.tests[0];
        Search primary;
        primary.init(extension, root, cap, 2'000'000);
        primary.gen(root.need, 0);
        std::cout << "witness=" << index << " cap=" << cap << " mode=" << mode
                  << " root=" << root.j << " primary_nodes=" << primary.nodes
                  << " primary_solutions=" << primary.solutions.size()
                  << " primary_cpu=" << tuned::cpu(std::clock() - start);
        if (primary.truncated) {
            ++unresolved;
            std::cout << " primary_limit=" << (primary.nodes > cap ? "nodes" : "solutions")
                      << " verdict=limit" << std::endl;
            continue;
        }
        std::cout << " primary_limit=none";
        const auto result = tuned::solve(extension, primary, adaptive, wide, audit);
        unresolved += !result.alive.empty();
        std::cout << " secondary_limits=" << result.secondary_limits
                  << " retained=" << result.alive.size()
                  << " verdict=" << (result.alive.empty() ? "excluded" : "open")
                  << " total_cpu=" << tuned::cpu(std::clock() - start) << std::endl;
        if (audit) {
            const auto old = tuned::retained(extension, primary);
            assert(result.secondary_limits == 0);
            assert(old.alive == result.alive);
            assert(adaptive || old.counts == result.counts);
            std::cout << "audit witness=" << index << " exact verdict PASS" << std::endl;
        }
    }
    return unresolved ? 2 : 0;
}
