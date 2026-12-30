from collections import Counter
from functools import cache
from itertools import combinations, product
from pathlib import Path
import sys


def require(condition, label):
    if not condition:
        raise ValueError(label)


def bits(mask):
    while mask:
        bit = mask & -mask
        yield bit.bit_length() - 1
        mask ^= bit


def vector_mask(indices):
    return sum(1 << i for i in indices)


def normalize(vector):
    scale = next(value for value in vector if value)
    return tuple((scale * value) % 3 for value in vector)


def geometry():
    points = [
        p for p in product(range(3), repeat=4)
        if next((value for value in p if value), 0) == 1
    ]
    index = {point: i for i, point in enumerate(points)}
    lines = set()
    for a, b in combinations(points, 2):
        third = normalize(tuple((i + j) % 3 for i, j in zip(a, b)))
        fourth = normalize(tuple((i - j) % 3 for i, j in zip(a, b)))
        lines.add(vector_mask(index[point] for point in (a, b, third, fourth)))
    require(len(points) == 40 and len(lines) == 130, "projective geometry count")
    require(all(line.bit_count() == 4 for line in lines), "projective line size")
    for a, b in combinations(range(40), 2):
        pair = (1 << a) | (1 << b)
        require(sum(line & pair == pair for line in lines) == 1, "line through a pair")
    return points, tuple(sorted(lines))


def positive_coordinates(points, records):
    # Evaluate each of the 3^10 quadratics simultaneously on all forty points.
    # The disjoint bitmasks give exactly the coordinates of its values 1 and 2.
    monomials = []
    for i in range(4):
        for j in range(i, 4):
            values = [(p[i] * p[j]) % 3 for p in points]
            monomials.append(tuple(
                vector_mask(p for p, value in enumerate(values) if value == trit)
                for trit in (1, 2)
            ))

    def add(ones, twos, other_ones, other_twos):
        zero = ~(ones | twos)
        other_zero = ~(other_ones | other_twos)
        return (
            (ones & other_zero) | (other_ones & zero) | (twos & other_twos),
            (twos & other_zero) | (other_twos & zero) | (ones & other_ones),
        )

    evaluations = [(0, 0)]
    for monomial in monomials:
        evaluations = evaluations + [
            add(*current, *term)
            for current in evaluations
            for term in (monomial, monomial[::-1])
        ]
    require(len(evaluations) == 59049, "quadratic coefficient count")
    results = {deleted: 0 for deleted in records}
    for ones, twos in evaluations:
        for deleted in records:
            if (ones & deleted).bit_count() == 11 and twos & deleted == 0:
                results[deleted] |= deleted ^ (ones & deleted)
    return results


def choose_exact_cover(traces):
    """Return a function finding partitions by a specified number of lines."""
    empty_count = traces.count(0)
    by_point = [[] for _ in range(40)]
    for line, trace in enumerate(traces):
        for point in bits(trace):
            by_point[point].append((line, trace))

    @cache
    def search(uncovered, slots):
        if uncovered == 0:
            return () if 0 <= slots <= empty_count else None
        if slots <= 0 or uncovered.bit_count() > 4 * slots:
            return None
        # Every partition contains exactly one row at the first uncovered point.
        point = (uncovered & -uncovered).bit_length() - 1
        for line, trace in by_point[point]:
            if trace & uncovered == trace:
                tail = search(uncovered ^ trace, slots - 1)
                if tail is not None:
                    return (line, *tail)
        return None

    def cover(uncovered, slots):
        lines = search(uncovered, slots)
        if lines is None:
            return None
        padding = tuple(i for i, trace in enumerate(traces) if trace == 0)[: slots - len(lines)]
        witness = lines + padding
        require(len(witness) == slots and len(set(witness)) == slots, "wrong witness line count")
        remaining = uncovered
        for line in witness:
            trace = traces[line]
            require(trace & remaining == trace, "overlapping or outside trace")
            remaining ^= trace
        require(remaining == 0, "cover misses a visible point")
        return witness

    return cover


def singleton_pack(options):
    """Each option is a subset of the two singleton lines, encoded in two bits."""
    return next((
        (a, b, c) for a, b, c in product(*options)
        if (a | b | c) == 3 and (a & b) == (a & c) == (b & c) == 0
    ), None)


def test_point(lines, visible, x):
    pencil = [line & visible for line in lines if line & (1 << x)]
    counts = Counter(trace.bit_count() for trace in pencil)
    profile = tuple(counts[size] for size in range(4))
    require(sum(pencil) == visible and len(pencil) == 13, "incorrect pencil partition")
    if counts[3] < 4:
        return profile, None
    if profile != (0, 2, 7, 4):
        return profile, "profile"

    singles = sorted(trace for trace in pencil if trace.bit_count() == 1)
    triples = sorted(trace for trace in pencil if trace.bit_count() == 3)
    covers = choose_exact_cover(tuple(line & visible for line in lines if line & (1 << x) == 0))
    feasible = {}
    for a, b in combinations(range(4), 2):
        feasible[a, b] = tuple(
            chosen for chosen in range(4)
            if covers(
                visible ^ (triples[a] | triples[b] | sum(singles[i] for i in bits(chosen))), 6
            ) is not None
        )
    witnesses = []
    for g in range(4):
        others = [h for h in range(4) if h != g]
        pack = singleton_pack([feasible[min(g, h), max(g, h)] for h in others])
        if pack is not None:
            witnesses.append((g, pack))
    return profile, (tuple(triples), feasible, witnesses)


def controls():
    # Matching the same uncovered points with different assigned line counts.
    cover = choose_exact_cover((0, 0b0011, 0b1100, 0b1111, 0b0101))
    require(cover(0b1111, 1) == (3,), "one-line exact cover")
    require(cover(0b1111, 2) is not None, "two-line exact cover")
    require(cover(0b1111, 3) == (1, 2, 0), "empty assigned line padding")
    require(cover(0b1111, 4) is None, "empty slots cannot be reused")
    require(cover(0b1110, 2) is None, "cover must stay inside remainder")
    require(singleton_pack([(1,), (2,), (0,)]) == (1, 2, 0), "matching singleton ownership")
    require(singleton_pack([(1,), (1, 2), (2,)]) is None, "singleton reuse forbidden")
    require(singleton_pack([(0,), (0,), (0,)]) is None, "singleton omission forbidden")
    print("controls exact_cover_empty_lines_and_singleton_partition PASS")


def main(path):
    controls()
    rows = [line.split() for line in path.read_text().splitlines() if line.startswith("residual ")]
    records = [int(row[1]) for row in rows]
    universe = (1 << 40) - 1
    require(len(records) == len(set(records)) == 29, "expected 29 distinct residual rows")
    require(all(mask <= universe and mask.bit_count() == 12 for mask in records), "deleted mask")
    points, lines = geometry()
    positive = positive_coordinates(points, records)
    profiles = Counter()
    excluded = {}
    for deleted in records:
        visible = universe ^ deleted
        reasons = []
        print(f"mask={deleted} positive={tuple(bits(positive[deleted]))}")
        for x in bits(positive[deleted]):
            profile, result = test_point(lines, visible, x)
            profiles[profile] += 1
            print(f"  x={x} profile={profile}", end="")
            if result is None:
                print(" fewer_than_four_triples")
            elif result == "profile":
                print(" impossible_profile")
                reasons.append((x, "profile"))
            else:
                triples, feasible, witnesses = result
                print(f" triples={triples} feasible_subsets={feasible} witnesses={witnesses}")
                if not witnesses:
                    reasons.append((x, "pencils"))
        if reasons:
            excluded[deleted] = reasons
    print(f"profiles={dict(sorted(profiles.items()))}")
    print(f"excluded={excluded}")
    print(f"open={[mask for mask in records if mask not in excluded]}")
    print(f"checked={len(records)} excluded={len(excluded)} remainder={len(records) - len(excluded)}")
    require(len(excluded) == 16, "exclusion count differs from the claimed 16")
    print("PASS")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
