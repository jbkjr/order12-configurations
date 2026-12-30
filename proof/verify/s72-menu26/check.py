"""Check the anchor order of each record against independently constructed menus."""
import argparse
from collections import Counter
from hashlib import sha256
from itertools import combinations, product
from pathlib import Path


HERE = Path(__file__).resolve().parent
DECKS = {
    137482218327: (
        39684, 5403, "ad72f6063df34d3aace7029824fe8183a3fdd15dcf520847d4835b2c0e87a06a",
    ),
    26048868699: (
        43925, 5247, "d8ccec88d7be6867e3eeed9525772d13cc3f7d461a30079e3b72307d0886f971",
    ),
}
CLASSIC_BUDGETS = {
    (400000, 1), (1000000, 4), (4000000, 12),
    (12000000, 36), (5000000, 6), (25000000, 20),
}
WIDE_BUDGETS = {(5000000, 1), (12000000, 1), (25000000, 1)}
FULL = (1 << 26) - 1


def indices(mask):
    while mask:
        bit = mask & -mask
        yield bit.bit_length() - 1
        mask ^= bit


def normalized(vector):
    lead = next(coefficient for coefficient in vector if coefficient)
    return tuple(coefficient * lead % 3 for coefficient in vector)


def projective_lines():
    points = sorted({normalized(v) for v in product(range(3), repeat=4) if any(v)})
    index = {point: i for i, point in enumerate(points)}
    assert len(points) == 40
    lines = set()
    for i, j in combinations(range(40), 2):
        u, v = points[i], points[j]
        plus = normalized(tuple((a + b) % 3 for a, b in zip(u, v, strict=True)))
        minus = normalized(tuple((a - b) % 3 for a, b in zip(u, v, strict=True)))
        lines.add((1 << i) | (1 << j) | (1 << index[plus]) | (1 << index[minus]))
    assert len(lines) == 130 and all(line.bit_count() == 4 for line in lines)
    return sorted(lines)


def build_deck(path, traces, outside_count, witness_count, digest):
    data = path.read_bytes()
    assert sha256(data).hexdigest() == digest
    header, *deck = data.splitlines()
    assert list(map(int, header.split())) == traces
    assert all(traces)

    singleton_counts = [traces.count(1 << i) for i in range(26)]
    eligible_singletons = sum(1 << i for i, count in enumerate(singleton_counts) if count)
    unique_singletons = sum(1 << i for i, count in enumerate(singleton_counts) if count == 1)
    named_rows = [0] * 130
    singleton_rows = [0] * 26
    outer = set()
    witnesses = []
    for record in deck:
        parts, count, *names = map(int, record.split())
        assert parts in (10, 13) and count == len(names)
        signature = tuple(names)
        assert tuple(sorted(set(names))) == signature
        occupied = 0
        for source_line in names:
            assert 0 <= source_line < len(traces)
            trace = traces[source_line]
            assert 2 <= trace.bit_count() <= (3 if parts == 13 else 4)
            assert not (occupied & trace)
            occupied |= trace
        singletons = FULL ^ occupied
        assert not (singletons & ~eligible_singletons)
        assert singletons.bit_count() + count == parts

        if parts == 13:
            witnesses.append((signature, singletons))
        else:
            assert not witnesses and signature not in outer
            bit = 1 << len(outer)
            for source_line in names:
                named_rows[source_line] |= bit
            for position in indices(singletons):
                singleton_rows[position] |= bit
            outer.add(signature)
    assert len(outer) == outside_count and len(witnesses) == witness_count
    assert len(set(witnesses)) == witness_count
    return witnesses, named_rows, singleton_rows, unique_singletons


def anchor_order(signature, singletons, traces, old_names, named_rows, singleton_rows, unique):
    # Each outer signature has one bit. Intersections detect how many old
    # names it has in common with the inserted signature.
    shared = repeated = 0
    for source_line in signature:
        repeated |= named_rows[source_line] & shared
        shared |= named_rows[source_line]

    forced_positions = singletons & unique
    forced_rows = 0
    for position in indices(forced_positions):
        forced_rows |= singleton_rows[position]
    alternatives = [shared & ~(repeated | forced_rows)]
    for position in indices(singletons):
        # A singleton join at this position excludes every distinct forced join.
        incompatible = shared
        for other in indices(forced_positions & ~(1 << position)):
            incompatible |= singleton_rows[other]
        alternatives.append(singleton_rows[position] & ~incompatible)

    # A new name contains two points. Only old names can be anchors.
    menus = {}
    for name, source_line in enumerate(old_names):
        if traces[source_line].bit_count() + (source_line in signature) == 4:
            menus[name] = sum(
                (named_rows[source_line] & variant).bit_count() for variant in alternatives
            )
    return sorted(menus, key=lambda name: (menus[name], name)), max(menus.values())


def check_records(path, witnesses, traces, named_rows, singleton_rows, unique):
    data = path.read_bytes()
    old_names = [i for i, trace in enumerate(traces) if trace.bit_count() > 1]
    maximum_menu = maximum_later = total_covers = empty = 0
    methods = Counter()
    for witness, (record, (signature, singletons)) in enumerate(
        zip(data.decode().splitlines(), witnesses, strict=True)
    ):
        index, method, cap, tries, root, first_covers, *tail = record.split()
        index, cap, tries, root, first_covers = map(int, (index, cap, tries, root, first_covers))
        assert index == witness
        assert (method == "classic" and (cap, tries) in CLASSIC_BUDGETS) or (
            method == "wide" and (cap, tries) in WIDE_BUDGETS
        )
        assert 0 <= first_covers <= 2000000
        order, menu = anchor_order(
            signature, singletons, traces, old_names, named_rows, singleton_rows, unique
        )
        assert root in order[:tries], (path.name, witness, root, order[:tries])
        order.remove(root)
        assert len(tail) <= len(order)
        remaining = first_covers
        for anchor, item in zip(order, tail):
            recorded_anchor, survivors = map(int, item.split(":"))
            assert recorded_anchor == anchor, (path.name, witness, recorded_anchor, anchor)
            assert remaining > 0 and 0 <= survivors <= remaining
            remaining = survivors
        assert remaining == 0
        maximum_menu = max(maximum_menu, menu)
        maximum_later = max(maximum_later, len(tail))
        total_covers += first_covers
        empty += first_covers == 0
        methods[method] += 1
    print(
        path.stem, "records", len(witnesses), "methods", dict(sorted(methods.items())),
        "first covers", total_covers, "empty", empty,
        "largest menu", maximum_menu, "maximum later anchors", maximum_later,
        "record SHA-256", sha256(data).hexdigest(),
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "inputs", type=Path, nargs="?", default=HERE.parent / "s72-inner26" / "build",
        help="build directory containing the prepared input decks",
    )
    args = parser.parse_args()
    lines = projective_lines()
    for deleted, (outside_count, witness_count, digest) in DECKS.items():
        visible = list(indices(((1 << 40) - 1) ^ deleted))
        assert len(visible) == 26
        traces = [
            sum(1 << i for i, point in enumerate(visible) if line >> point & 1)
            for line in lines
        ]
        witnesses, named_rows, singleton_rows, unique = build_deck(
            args.inputs / f"{deleted}.in", traces, outside_count, witness_count, digest
        )
        check_records(
            HERE.parent / "s72-joint26" / f"{deleted}.records",
            witnesses, traces, named_rows, singleton_rows, unique,
        )


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    main()
