"""Build projected ten-line and thirteen-line partitions on the two 28-sets."""
from itertools import combinations,product
from pathlib import Path
from collections import Counter

if not __debug__:
    raise RuntimeError('assertions required')
V=[v for v in product(range(3),repeat=4) if any(v) and next(x for x in v if x)==1]
def bits(t):
    while t:
        b=t&-t
        yield b.bit_length()-1
        t^=b
def mask(J):return sum(1<<j for j in J)
H=[mask(i for i,v in enumerate(V)if sum(a*b for a,b in zip(v,u))%3==0) for u in V]
L=sorted({a&b for a,b in combinations(H,2)})
index={l:i for i,l in enumerate(L)}
assert len(L)==130 and all(l.bit_count()==4 for l in L)

def partitions(D,n):
    inc=[[j for j,d in enumerate(D) if d>>i&1 and d.bit_count()>=2]for i in range(28)]
    order=sorted(range(28),key=lambda i:-len(inc[i]))
    limit=4 if n==10 else 3
    usable=[[j for j in t if D[j].bit_count()<=limit]for t in inc]
    def visit(left,used,m):
        if not left:
            if not m:yield used
            return
        if not m<=left.bit_count()<=m*limit:return
        for a in order:
            if left>>a&1:break
        for j in usable[a]:
            if left&D[j]==D[j]:yield from visit(left^D[j],used|(1<<j),m-1)
        if len(inc[a])<13:yield from visit(left^(1<<a),used,m-1)
    yield from visit((1<<28)-1,0,n)

def process(X,G,decks):
    xs=set(bits(X))
    visible=list(bits(((1<<40)-1)^X))
    D=[mask(i for i,x in enumerate(visible) if l>>x&1)for l in L]
    assert min(D)>0 and len(visible)==28
    assert all(sum(d>>i&1 for d in D)==13 for i in range(28))
    I=[i for i,d in enumerate(D) if d.bit_count()>=2]
    assert len({D[i]for i in I})==len(I)
    named={mask(j for j in I if L[j]>>x&1):x for x in xs}
    assert len(named)==12
    # Explicitly check each induced line map. Completeness of the group
    # supplied by the linear-map generator is not needed for soundness.
    maps=[]
    for p in G:
        assert sorted(p)==list(range(40)) and {p[x] for x in xs}==xs
        maps.append([index[mask(p[j] for j in bits(l))] for l in L])
    outer=list(partitions(D,10))
    inner=list(partitions(D,13))
    assert len(set(outer))==len(outer)
    assert len(set(inner))==len(inner) and set(named)<=set(inner)
    remaining=set(inner)-set(named)
    reps=[]
    for q in inner:
        if q not in remaining:continue
        T=list(bits(q))
        images={mask(p[j]for j in T)for p in maps}
        assert q in images and images<=remaining
        remaining-=images
        reps.append(T)
    assert not remaining
    name=Path("build")/str(X)
    with name.with_suffix('.in').open('w')as f:
        print(*D,file=f)
        for t in sorted(tuple(bits(q))for q in outer):print(10,len(t),*t,file=f)
        for n,t in enumerate(reps):
            print(13,len(t),*t,file=f)
            B=((1<<28)-1)^sum(D[j]for j in t)
            blocks=[D[i]+((1<<28) if i in t else 0) for i in I]+[(1<<28)|(1<<j) for j in bits(B)]
            assert len(set(blocks))==len(blocks)
            incidence=[0]*29
            for l in blocks:
                assert 2<=l.bit_count()<=4
                for y in bits(l):
                    assert not incidence[y]&l
                    incidence[y]|=l^(1<<y)
            assert all(a==((1<<29)-1)^(1<<i) for i,a in enumerate(incidence))
            print(X,n,len(blocks),*blocks,file=decks)
    print('mask',X,'maps',len(maps),'outer',len(outer),'inner',len(inner),'original',len(named),'representatives',len(reps),flush=True)
    print('singletons in original pencils',sorted(Counter(13-m.bit_count() for m in named).items()))
    # On the first mask, the nine coplanar deletions and the three
    # noncoplanar ones must be distinguishable by their singletons.
    if X==8598335319:
        plane=8191
        assert (plane&X).bit_count()==9 and plane in H
        assert next(l for l in L if l&X&~plane==X&~plane)&~plane==X&~plane
        assert all(13-m.bit_count()==(4 if x<13 else 1) for m,x in named.items())
        assert len(reps)==103 and len(outer)==15174
    else:
        assert len(reps)==227 and len(outer)==29376
        assert len(set(d for d in D if d.bit_count()==1))==1

if __name__=='__main__':
    with open('build/maps')as f,open('build/test29all.in','w')as decks:
        for expected in (8598335319,413282587):
            X,n=map(int,next(f).split())
            assert X==expected
            process(X,[list(map(int,next(f).split()))for _ in range(n)],decks)
        assert not f.read().strip()
