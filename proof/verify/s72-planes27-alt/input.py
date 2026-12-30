"""Check one-visible-base collinear completions by pointwise permutations."""
import argparse
from collections import Counter
from itertools import combinations, permutations, product
from pathlib import Path


HERE = Path(__file__).resolve().parent
COLORS = tuple(permutations(range(3)))


def encode(points):
    return sum(1 << point for point in points)


def indices(mask):
    while mask:
        bit = mask & -mask
        yield bit.bit_length() - 1
        mask ^= bit


def normalize(vector):
    scale = next(a for a in vector if a)
    return tuple(a * scale % 3 for a in vector)


def source_joins():
    points = sorted({normalize(v) for v in product(range(3), repeat=4) if any(v)})
    labels = {point: i for i, point in enumerate(points)}
    joins = {}
    for i, j in combinations(range(40), 2):
        u, v = points[i], points[j]
        plus = normalize(tuple((a + b) % 3 for a, b in zip(u, v, strict=True)))
        minus = normalize(tuple((a - b) % 3 for a, b in zip(u, v, strict=True)))
        line = frozenset({i, j, labels[plus], labels[minus]})
        joins[i, j] = joins[j, i] = line
    assert len(set(joins.values())) == 130 and all(len(line) == 4 for line in joins.values())
    return joins


def source_layers(base, visible, joins):
    through_base = {
        frozenset().union(*(joins[a, v] for a in base))
        for v in range(40) if v not in base
    }
    assert len(through_base) == 4
    assert all(len(sheet) == 13 and base <= sheet for sheet in through_base)
    return sorted(
        ((sheet & visible) - base for sheet in through_base),
        key=lambda layer: (-len(layer), encode(layer)),
    )


def layer_colorings(layer, directions, label, joins):
    points = sorted(layer)
    lines_at = [tuple(joins[p, x] for x in directions) for p in points]
    traces = {
        line: encode(label[p] for p in line & layer)
        for lines in lines_at for line in lines
    }
    hidden_bits = [1 << label[x] for x in directions]
    tables = set()

    def assign(i, assigned):
        if i == len(points):
            tables.add(tuple(sorted(
                traces[line] | hidden_bits[color] for line, color in assigned.items()
            )))
            return
        # Give all three source directions at this point a permutation of the
        # three hidden centers. A line already seen at a different point keeps
        # its color. Singleton source lines can have multiple labelings that
        # produce the same completed set of named traces.
        lines = lines_at[i]
        for colors in COLORS:
            if all(line not in assigned or assigned[line] == color
                   for line, color in zip(lines, colors, strict=True)):
                assign(i + 1, assigned | dict(zip(lines, colors, strict=True)))

    assign(0, {})
    return tables


def permute_centers(blocks, bits, permutation):
    hidden = sum(bits)
    return tuple(sorted(
        (block & ~hidden) | sum(bits[new] for old, new in enumerate(permutation) if block & bits[old])
        for block in blocks
    ))


def canonical(blocks, hidden_bits):
    return min(permute_centers(blocks, hidden_bits, permutation) for permutation in COLORS)


def completion_tables(base, visible, layers, lines, joins):
    assert [len(layer) for layer in layers] == [9, 9, 6, 0]
    directions = sorted(base - visible)
    assert len(directions) == 3
    ideal, = base & visible
    for layer in layers[2:]:
        for p in layer:
            through_p = {joins[p, q] for q in layer - {p}}
            assert any(ideal not in line for line in through_p)
            if len(layer) == 6:
                assert len(through_p) == 4 and all(len(line & base) == 1 for line in through_p)

    points = visible | base
    label = {p: i for i, p in enumerate(sorted(points))}
    hidden_bits = [1 << label[x] for x in directions]
    fixed = [encode(label[p] for p in base)]
    for line in lines - {base}:
        if not (line & set(directions)) and len(line & visible) >= 2:
            fixed.append(encode(label[p] for p in line & visible))
    colorings = [layer_colorings(layer, directions, label, joins) for layer in layers]
    first = min(colorings[0])
    assert len(colorings[0]) == 6
    assert {permute_centers(first, hidden_bits, colors) for colors in COLORS} == colorings[0]

    tables = Counter()
    invalid = 0
    for layer_tables in product((first,), *colorings[1:]):
        blocks = (*fixed, *sum(layer_tables, ()))
        position_sets = [tuple(indices(block)) for block in blocks]
        degrees = Counter(p for trace in position_sets for p in trace)
        assert set(degrees) == set(range(28))
        assert all(degrees[label[p]] <= 13 for p in visible)
        if any(degrees[label[x]] > 13 for x in directions):
            invalid += 1
            continue
        assert all(2 <= len(trace) <= 4 for trace in position_sets)
        assert len(blocks) <= 128
        pairs = Counter(pair for trace in position_sets for pair in combinations(trace, 2))
        assert len(pairs) == 378 and all(count == 1 for count in pairs.values())
        assert len(blocks) + sum(13 - degree for degree in degrees.values()) == 130
        tables[canonical(blocks, hidden_bits)] += 1
    return tables, hidden_bits, invalid, tuple(map(len, colorings))


def main():
    joins=source_joins()
    lines=set(joins.values())
    root=HERE.parent
    keys=[int(x)for x in (root/'s72-unrestricted27/residual.txt').read_text().splitlines()[-1].split()[2:]if int(x)not in (343882738459,209871167)]
    assert len(keys)==len(set(keys))==27
    mainroot=root/'s72-planes27/build'
    arcrows=(mainroot/'arcs').read_text().splitlines()
    exceptions=set()
    total=0
    for mask,row in zip(keys,arcrows,strict=True):
        seen=set(range(40))-set(indices(mask))
        seq={v:i for i,v in enumerate(sorted(seen))}
        expected=sorted(encode(seq[x]for x in l&seen)for l in lines if len(l&seen)>=2)
        assert list(map(int,row.split()))==[mask,27,len(expected),*expected]
        for base in lines:
            if len(base&seen)!=1:continue
            layers=source_layers(base,seen,joins)
            a,=base&seen
            for i,g in enumerate(layers):
                if len(g)!=9:continue
                total+=1
                for j,u in enumerate(layers):
                    if i==j:continue
                    if len(u)<2 or all(a in joins[p,q]for p,q in combinations(u,2)):
                        exceptions.add((mask,encode(base),encode(u)))
    assert total==54 and len(exceptions)==3
    print('Verified all 27 trace tables, 54 qualifying planes, three exceptional base and layer cases.')
    production=(mainroot/'K28').read_text().splitlines()
    offset=distinct=0
    for mask,m,u in sorted(exceptions):
        assert mask==4311759327 and u.bit_count()==2
        visible=set(range(40))-set(indices(mask|u))
        base=frozenset(indices(m))
        layers=source_layers(base,visible,joins)
        expected, hidden_bits, invalid, layer_counts = completion_tables(
            base, visible, layers, lines, joins
        )
        count = sum(expected.values())
        actual = Counter()
        for i, row in enumerate(production[offset:offset + count], offset):
            index, points, names, *blocks = map(int, row.split())
            assert index == i and points == 28 and names == len(blocks)
            assert blocks == sorted(set(blocks))
            assert all(0 < block < (1 << 28) and 2 <= block.bit_count() <= 4 for block in blocks)
            actual[canonical(blocks, hidden_bits)] += 1
        assert actual == expected, (encode(base), expected - actual, actual - expected)
        print(
            "base", encode(base), "layer options", *layer_counts, "accepted", count,
            "distinct", len(expected), "degree failures", invalid,
        )
        offset += count
        distinct += len(expected)
    assert offset == len(production) == 108
    print("PASS", offset, "tables", distinct, "distinct within base-line cases")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("enable assertions")
    main()
