"""Construct 26-position traces and verify proposed line permutations."""
from itertools import product,combinations
from pathlib import Path
from subprocess import run
if not __debug__:raise RuntimeError("enable assertions")
V=[v for v in product(range(3),repeat=4)if any(v) and next(a for a in v if a)==1]
def bits(n):
    while n:
        x=n&-n
        yield x.bit_length()-1
        n-=x
def mask(I):return sum(1<<i for i in I)
H=[mask(i for i,v in enumerate(V)if sum(a*b for a,b in zip(w,v))%3==0)for w in V]
L=sorted({a&b for a,b in combinations(H,2)})
assert len(L)==130 and min(l.bit_count()for l in L)==max(l.bit_count()for l in L)==4
index={l:i for i,l in enumerate(L)}
out=Path('build')
with (out/'stabilizers').open()as f:
    for line in f:
        X,k=map(int,line.split())
        xs=list(bits(X));ys=sorted(set(range(40))-set(xs))
        assert len(xs)==14 and any(not X&h for h in H)
        path=out/str(X)
        with path.with_suffix('.raw').open('w')as o:
            print(X,file=o)
            for l in L:
                print(mask(i for i,p in enumerate(ys)if l>>p&1),mask(i for i,p in enumerate(xs)if l>>p&1),file=o)
            assert 0<k<=144
            print(k,file=o)
            for i in range(k):
                p=list(map(int,next(f).split()))
                assert sorted(p)==list(range(40)) and set(p[j]for j in xs)==set(xs)
                perm=[index[mask(p[j]for j in bits(l))]for l in L]
                assert sorted(perm)==list(range(130))
                print(*perm,file=o)
