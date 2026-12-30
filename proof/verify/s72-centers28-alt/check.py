"""Independently enumerate the incidence tables for the collinear-center case."""
import argparse
from collections import Counter, defaultdict
from itertools import combinations, product
from pathlib import Path


HERE = Path(__file__).resolve().parent
VERIFY = HERE.parent


def encode(indices):
    return sum(1 << i for i in indices)


def normalize(vector):
    leading = next(a for a in vector if a)
    return tuple(a * leading % 3 for a in vector)


def geometry():
    points = sorted({normalize(v) for v in product(range(3), repeat=4) if any(v)})
    index = {point: i for i, point in enumerate(points)}
    joins = {}
    for i, j in combinations(range(len(points)), 2):
        u, v = points[i], points[j]
        plus = normalize(tuple((a + b) % 3 for a, b in zip(u, v, strict=True)))
        minus = normalize(tuple((a - b) % 3 for a, b in zip(u, v, strict=True)))
        joins[i, j] = frozenset({i, j, index[plus], index[minus]})
    lines = set(joins.values())
    assert len(points) == 40 and len(lines) == 130 and all(len(line) == 4 for line in lines)
    return lines, joins


def full_sheets(base, visible, joins):
    points = set(range(40))
    planes = set()
    for p in points - base:
        # The four joins from p to the base fill the plane they span.
        plane = frozenset().union(*(joins[tuple(sorted((p, a)))] for a in base))
        assert len(plane) == 13 and base <= plane
        planes.add(plane)
    assert len(planes) == 4
    return [plane for plane in planes if plane - base <= visible]


def components(points, directions):
    links = {p: {p} for p in points}
    for _, trace in directions:
        for p in trace:
            links[p].update(trace)
    unseen = set(points)
    groups = []
    while unseen:
        first = min(unseen)
        stack = [first]
        unseen.remove(first)
        group = {first}
        while stack:
            p = stack.pop()
            adjacent = unseen & links[p]
            unseen.difference_update(adjacent)
            group.update(adjacent)
            stack.extend(adjacent)
        groups.append(group)
    return groups


def canonical(blocks, center_labels):
    # Either naming of the two hidden centers represents the same table.
    original = tuple(sorted(blocks))
    reversed_centers = tuple(sorted(
        block ^ center_labels if (block & center_labels).bit_count() == 1 else block
        for block in blocks
    ))
    return min(original, reversed_centers)


def enumerate_tables(base, visible, lines):
    centers = sorted(base - visible)
    points = visible | base
    assert len(centers) == 2 and len(points) == 30
    label = {p: i for i, p in enumerate(sorted(points))}
    center_labels = encode(label[p] for p in centers)
    fixed = [base]
    directions = []
    for line in lines - {base}:
        trace = line & visible
        missing_directions = line & set(centers)
        if missing_directions:
            direction, = missing_directions
            assert not (trace & base)
            if trace:
                directions.append((centers.index(direction), trace))
        elif len(trace) >= 2:
            fixed.append(trace)

    for p in visible - base:
        assert sorted(direction for direction, trace in directions if p in trace) == [0, 1]
    groups = components(visible - base, directions)
    tables = Counter()
    invalid_degrees = 0
    for values in product(range(2), repeat=len(groups) - 1):
        # Fix the first point's orientation to remove the simultaneous swap.
        orientation = {
            p: choice
            for group, choice in zip(groups, (0, *values), strict=True)
            for p in group
        }
        blocks = fixed + [
            trace | {centers[direction ^ orientation[min(trace)]]}
            for direction, trace in directions
        ]
        assert all(2 <= len(block) <= 4 for block in blocks)
        degrees = Counter(p for block in blocks for p in block)
        assert set(degrees) == points
        assert all(degrees[p] <= 13 for p in visible)
        if any(degrees[p] > 13 for p in centers):
            invalid_degrees += 1
            continue

        pairs = Counter(pair for block in blocks for pair in combinations(sorted(block), 2))
        assert len(pairs) == 435 and all(count == 1 for count in pairs.values())
        assert len(blocks) + sum(13 - degrees[p] for p in points) == 130
        table = tuple(encode(label[p] for p in block) for block in blocks)
        tables[canonical(table, center_labels)] += 1
    return center_labels, tables, invalid_degrees


def recorded_tables(build, center_labels):
    inputs = (build / "inputs").read_text().splitlines()
    jobs = (build / "jobs").read_text().splitlines()
    by_case = defaultdict(Counter)
    switches = set()
    for i, (job, data) in enumerate(zip(jobs, inputs, strict=True)):
        index, deleted, base, flip, points, count = map(int, job.split())
        row_index, row_points, row_count, *blocks = map(int, data.split())
        assert index == row_index == i
        assert points == row_points == 30 and count == row_count == len(blocks) <= 128
        assert flip >= 0 and flip % 2 == 0 and (deleted, base, flip) not in switches
        switches.add((deleted, base, flip))
        assert blocks == sorted(set(blocks))
        assert all(0 < block < (1 << 30) and 2 <= block.bit_count() <= 4 for block in blocks)
        case = deleted, base
        by_case[case][canonical(blocks, center_labels[case])] += 1
    return by_case


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "build", type=Path, nargs="?", default=VERIFY / "s72-centers28" / "build",
        help="directory containing the production jobs and inputs",
    )
    args = parser.parse_args()

    residual = (VERIFY / "s72-twoarc" / "results.txt").read_text().splitlines()
    deleted_masks = [int(row.split()[1]) for row in residual if row.startswith("residual ")]
    assert len(deleted_masks) == len(set(deleted_masks)) == 10
    lines, joins = geometry()
    expected = {}
    center_labels = {}
    omitted = []
    total_invalid = 0
    for mask in deleted_masks:
        visible = {i for i in range(40) if not (mask >> i & 1)}
        assert len(visible) == 28
        qualifying = 0
        for base in sorted(lines, key=encode):
            if len(base & visible) != 2 or len(full_sheets(base, visible, joins)) < 2:
                continue
            qualifying += 1
            case = mask, encode(base)
            labels, tables, invalid = enumerate_tables(base, visible, lines)
            assert tables
            center_labels[case] = labels
            expected[case] = tables
            total_invalid += invalid
            print(*case, "tables", sum(tables.values()), "invalid degrees", invalid)
        if not qualifying:
            omitted.append(mask)
    actual = recorded_tables(args.build, center_labels)
    assert set(actual) == set(expected)
    for case in expected:
        assert actual[case] == expected[case], (
            case, expected[case] - actual[case], actual[case] - expected[case]
        )
    total = sum(sum(tables.values()) for tables in expected.values())
    distinct = sum(len(tables) for tables in expected.values())
    masks = len({mask for mask, _ in expected})
    assert len(expected) == 14 and masks == 8 and total == 144
    print("PASS", total, "tables,", distinct, "distinct within cases,", len(expected), "lines across", masks, "masks")
    print("Degree failures", total_invalid, "omitted masks", *omitted)


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    main()
