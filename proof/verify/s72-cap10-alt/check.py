"""Independent finite checks for a ten-cap puncture of PG(3,3)."""
from itertools import combinations, combinations_with_replacement, product
from math import comb

CAP_SIZE = 10
VISIBLE = 30
AMBIENT_DEGREE = 13
EXTERIOR = 127
EMPTY = 27


def normal_projective(v):
    return next((c for c in v if c), 0) == 1


def singleton_planes():
    """A projected nine-set with no complete line misses a line."""
    points = tuple(v for v in product(range(3), repeat=3) if normal_projective(v))
    lines = {frozenset(i for i, p in enumerate(points)
                       if sum(x*y for x, y in zip(p, n, strict=True)) % 3 == 0)
             for n in points}
    assert len(points) == len(lines) == 13
    assert all(len(line) == 4 for line in lines)
    good = []
    bad = 0
    for nine in combinations(range(13), 9):
        complement = frozenset(range(13)) - set(nine)
        if any(complement.isdisjoint(line) for line in lines):
            bad += 1
        else:
            good.append(complement)
    assert set(good) == lines and bad == 702
    return len(good), bad


def partitions(n, minimum):
    """Nondecreasing positive group sizes summing to n."""
    if n == 0:
        yield ()
    for size in range(minimum, n + 1):
        for tail in partitions(n - size, size):
            yield (size, *tail)


def pencil_multiplicities(minimum_group=2):
    """Cost central lines by the outer-line pairs consumed on each."""
    possible, impossible = [], {}
    for c in range(3, 13):
        outside = AMBIENT_DEGREE - c
        groups = list(partitions(outside, minimum_group))
        minimum_pairs = min((sum(comb(x, 2) for x in p) for p in groups), default=None)
        if minimum_pairs is None or c*minimum_pairs > comb(outside, 2):
            impossible[c] = (minimum_pairs, comb(outside, 2))
        else:
            possible.append(c)
    return tuple(possible), impossible


def local_profiles(multiplicities):
    result = {}
    for k in range(8, 14):
        choices = [c for c in multiplicities if c % 3 == k % 3 and c <= k]
        possible = [(p, sum(comb(c, 2) for c in p))
                    for p in combinations_with_replacement(choices, CAP_SIZE)
                    if sum(p) == 4*k - VISIBLE]
        if possible:
            result[k] = possible
    return result


def exterior_profiles(allowed_k, ordered_pairs=True):
    ks = tuple(sorted(allowed_k))
    def search(i, remaining, incidence, pairs, prefix):
        if i == len(ks):
            if remaining == incidence == 0 and (not ordered_pairs or pairs == 0):
                yield tuple(prefix)
            return
        e = AMBIENT_DEGREE - ks[i]
        for number in range(remaining + 1):
            more_incidence = incidence - number*e
            more_pairs = pairs - number*e*(e-1)
            if more_incidence < 0 or (ordered_pairs and more_pairs < 0):
                break
            yield from search(i + 1, remaining - number, more_incidence, more_pairs, (*prefix, number))
    return list(search(0, EXTERIOR, EMPTY*AMBIENT_DEGREE, EMPTY*(EMPTY-1), ()))


def pair_capacity(population, profiles):
    return sum(n * max(pairs for _, pairs in profiles[k])
               for n, k in zip(population, sorted(profiles), strict=True))


def attainable(population, profiles, target):
    sums = {0}
    for n, k in zip(population, sorted(profiles), strict=True):
        weights = {pairs for _, pairs in profiles[k]}
        for _ in range(n):
            sums = {a+b for a in sums for b in weights if a+b <= target}
    return target in sums


def check():
    print("PG(2,3) singleton-plane check: good nine-sets, rejected nine-sets", singleton_planes())
    feasible, impossible = pencil_multiplicities()
    assert feasible == (3, 4, 5) and set(impossible) == set(range(6, 13))
    assert 6 in pencil_multiplicities(minimum_group=1)[0]
    print("Groupings reject concurrence ≥6 and <13:", impossible)
    profiles = local_profiles((0, 1, *feasible))
    assert sorted(profiles) == [9, 10, 12, 13]
    assert all(len(rows) == 1 for rows in profiles.values())
    assert [rows[0][1] for rows in profiles.values()] == [6, 0, 18, 24]
    print("Local (concurrence vector, pair contribution)", profiles)
    populations = exterior_profiles(profiles)
    assert populations == [(a, 117-2*a, 2*a, 10-a) for a in range(11)]
    needed = CAP_SIZE*comb(AMBIENT_DEGREE, 2)
    capacity = max(pair_capacity(row, profiles) for row in populations)
    assert (capacity, needed) == (420, 780)
    print("Exterior populations", populations)
    print("Maximum concurrence pairs", capacity, "required", needed)

    allow_six = local_profiles((0, 1, *feasible, 6))
    assert attainable(populations[-1], allow_six, needed)
    print("Control: allowing sixfold concurrency permits exactly 780 pairs in the arithmetic relaxation.")
    allow_restoration = local_profiles((0, 1, *feasible, 13))
    assert attainable(populations[0], allow_restoration, needed)
    print("Control: allowing 13-fold concurrency permits exactly 780 pairs in the arithmetic relaxation.")
    weak_moments = exterior_profiles(profiles, ordered_pairs=False)
    assert any(attainable(row, profiles, needed) for row in weak_moments
               if pair_capacity(row, profiles) == needed)
    print("Control: omitting the empty-line pair moment permits exactly 780 pairs.")


if __name__ == "__main__":
    check()
