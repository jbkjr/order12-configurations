"""Reconstruct the 4311757279 anchor menu without the project generator."""

from collections import Counter
from itertools import combinations, product
from pathlib import Path

X = 4311757279
FULL = (1 << 40) - 1
S = FULL ^ X
AXES = (113, 1352, 2244, 4674)
POINTS = tuple(v for v in product(range(3), repeat=4)
               if next((a for a in v if a), 0) == 1)
INDEX = {v: i for i, v in enumerate(POINTS)}


def point_mask(indices):
    return sum(1 << i for i in indices)


def bits(mask):
    while mask:
        low = mask & -mask
        yield low.bit_length() - 1
        mask ^= low


def canonical(v):
    a = next(n for n in v if n)
    return tuple(a*n % 3 for n in v)


def lines_by_spans():
    lines = set()
    for i,j in combinations(range(40),2):
        u,v = POINTS[i],POINTS[j]
        a = INDEX[canonical(tuple((x+y)%3 for x,y in zip(u,v,strict=True)))]
        b = INDEX[canonical(tuple((x-y)%3 for x,y in zip(u,v,strict=True)))]
        mask = point_mask({i,j,a,b})
        assert mask.bit_count()==4
        lines.add(mask)
    assert len(lines)==130
    return sorted(lines)


def main():
    assert __debug__ and len(POINTS)==40 and S.bit_count()==28
    lines=lines_by_spans()
    traces=[line&S for line in lines]
    named=[j for j,m in enumerate(traces) if m.bit_count()>=2]
    singles=Counter(m for m in traces if m.bit_count()==1)
    assert len(named)==120
    assert singles=={1<<5:2, 1<<9:2, 1<<10:2, 1<<11:1}
    for j in bits(S):
        assert sum(m>>j&1 for m in traces)==13
    anchor_trace=point_mask((17,25,36))
    anchor,=(i for i,m in enumerate(traces) if m==anchor_trace)
    assert lines[anchor]^anchor_trace==1<<6

    planes=[point_mask(i for i,v in enumerate(POINTS)
                       if sum(a*b for a,b in zip(v,form,strict=True))%3==0)
            for form in POINTS]
    grids=[]
    for axis in AXES:
        assert axis in lines and (axis&S).bit_count()==1
        complete=[p&~axis for p in planes if p&axis==axis and p&~axis&X==0]
        assert len(complete)==2 and all(g.bit_count()==9 for g in complete)
        pair=[]
        for g in complete:
            contained={i for i,m in enumerate(traces) if (m&g).bit_count()>=2}
            assert len(contained)==12 and all((traces[i]&g).bit_count()==3 for i in contained)
            pair.append(contained)
        for a,g in enumerate(complete):
            assert not g&complete[1-a]
            for p in bits(g):
                pencil={i for i,m in enumerate(traces) if m>>p&1}
                connectors={i for i in pencil if traces[i]&complete[1-a]}
                assert len(connectors)==9 and not connectors&pair[a]
                assert len(pencil&pair[a])==4 and (pencil&pair[a])|connectors==pencil
        grids.append(pair)
        print('frame',axis,'visible axis point',next(bits(axis&S)),
              'grid vertices',*[tuple(bits(g)) for g in complete])

    exact_single,=(j for j,m in enumerate(traces) if m==1<<11)
    use=[j for j in named+[exact_single] if not traces[j]&anchor_trace]
    labels={j:i for i,j in enumerate(use)}
    local={j:traces[j] for j in use}
    assert exact_single in labels
    demand=(1<<len(use))-1
    # Every named trace in a row through the anchor must be disjoint from it.
    alternatives={i:[(m,1<<labels[j]) for j,m in local.items() if m>>i&1]
                  for i in bits(S^anchor_trace)}
    for m,count in singles.items():
        if count>1 and not m&anchor_trace:
            alternatives[next(bits(m))].append((m,0))
    grid_filter=[(point_mask(labels[j] for j in g if j in labels), int(anchor in g))
                 for pair in grids for g in pair]
    all_rows=[]
    restricted=[]

    def visit(remaining,slots,selection):
        if not remaining:
            assert selection and selection & ~demand==0
            all_rows.append(selection)
            d=[(selection&mask).bit_count()+have_anchor for mask,have_anchor in grid_filter]
            assert all(d[i]==d[i+1] for i in range(0,len(d),2))
            if max(d)<=2:
                restricted.append(selection)
            return
        if remaining.bit_count()>4*slots:
            return
        pivot=next(bits(remaining))
        for trace,name in alternatives[pivot]:
            if trace&remaining==trace:
                visit(remaining^trace,slots-1,selection|name)

    visit(S^anchor_trace,12,0)
    assert len(all_rows)==len(set(all_rows))==5045
    assert len(restricted)==len(set(restricted))==4799
    def words(n):
        return n&((1<<64)-1), n>>64
    with Path('build/rows.in').open('w') as f:
        print(len(use),*words(demand),file=f)
        for rows in (restricted,all_rows):
            print(len(rows),file=f)
            for row in rows:
                print(*words(row),file=f)
    print('anchor source ID',anchor,'required names',len(use),
          'restricted partitions',len(restricted),'unrestricted partitions',len(all_rows))


if __name__=='__main__':
    main()
