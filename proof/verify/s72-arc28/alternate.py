"""Exact second route via the weight-two coordinates and 576 verified maps."""
from itertools import combinations, product, permutations
from functools import lru_cache
from collections import Counter

if not __debug__:
    raise RuntimeError("assertions required")

V=[v for v in product(range(3),repeat=4) if any(v) and next(x for x in v if x)==1]
def weight(v):return sum(x!=0 for x in v)
def normalize(v):
    b=next(x for x in v if x)
    return tuple(b*x%3 for x in v)
def action(g):
    f=[V.index(normalize([sum(a*b for a,b in zip(v,w))%3 for w in zip(*g)])) for v in V]
    assert len(set(f))==40
    return f
X={i for i,v in enumerate(V)if weight(v)==2}
S=set(range(40))-X
to_mask=action([(0,1,1,0),(0,1,1,2),(0,1,2,0),(1,2,2,1)])
assert sum(1<<to_mask[i] for i in X)==209871159
H=[frozenset(i for i,y in enumerate(V)if sum(a*b for a,b in zip(v,y))%3==0)for v in V]
L=sorted({h&k for h,k in combinations(H,2)},key=lambda t:sum(1<<i for i in t))
D=[l&S for l in L]
assert len(set(D))==len(L)==130 and min(map(len,D))==1
assert all(sum(i in d for d in D)==13 for i in S)
I=range(130)
tags={l:i for i,l in enumerate(L)}
G=[]
frames=[[v for v in V if weight(v)==1]]
for a in range(2):
    frames.append([v for v in V if weight(v)==4 and v.count(2)%2==a])
for f in frames:
    assert len(f)==4
    for cols in permutations(f):
        for signs in product((1,2),repeat=3):
            p=action([tuple(a*x%3 for x in c)for a,c in zip((1,)+signs,cols)])
            assert {p[i]for i in X}==X
            G.append(tuple(tags[frozenset(p[i]for i in l)]for l in L))
assert len(set(G))==576

# Use point masks in the ambient 40-point indexing and leave all line IDs intact.
A=[sum(1<<i for i in d) for d in D]
avail={i:[j for j in I if i in D[j]]for i in S}
def ids(m):
    while m:
        t=m&-m
        yield t.bit_length()-1
        m-=t

@lru_cache(maxsize=140000)
def cover(r,k,b):
    if not r:return (0,) if k==0 else ()
    if r.bit_count()<k or r.bit_count()>b*k:return ()
    i=r.bit_length()-1
    return tuple((1<<j)|t for j in avail[i] if len(D[j])<=b and r&A[j]==A[j]
                 for t in cover(r^A[j],k-1,b))
vis=sum(1<<i for i in S)
outer=cover(vis,10,4)
inside=set(cover(vis,13,3))
cover.cache_clear()
assert len(outer)==10692 and len(inside)==67032
old={sum(1<<j for j,l in enumerate(L)if x in l)for x in X}
assert len(old)==12 and old<=inside
inside-=old
roots=[j for j in I if len(D[j])==3]
other={a:[m^(1<<a) for m in outer if m>>a&1]for a in roots}
needs={a:sum(1<<j for j in I if not A[j]&A[a])for a in roots}
assert all(len(other[a])==848 and needs[a].bit_count()==93 for a in roots)
print("all",len(outer),len(inside),len(old),len(G),flush=True)

def can_complete(m,a):
    goal=needs[a]&~m
    assert goal.bit_count()==81
    choices={j:[] for j in ids(goal)}
    for w in other[a]:
        if not w&m:
            for j in ids(w):choices[j].append(w)
    def fit(r):
        if not r:return True
        best=None
        for j in ids(r):
            use=[s for s in choices[j] if r&s==s]
            if not use:return False
            if best is None or len(use)<len(best):best=use
        return any(fit(r^u) for u in best)
    return fit(goal)

counts=Counter()
while inside:
    m=min(inside)
    parts=list(ids(m))
    images={sum(1<<g[j]for j in parts)for g in G}
    assert m in images and images<=inside
    inside-=images
    for a in parts:
        if a in other and not can_complete(m,a):break
    else:raise AssertionError(m)
    counts[len(images)]+=1
print("orbit sizes and counts",sorted(counts.items()))
assert sum(counts.values())==171 and sum(k*v for k,v in counts.items())==67020
print("All other partitions excluded")
