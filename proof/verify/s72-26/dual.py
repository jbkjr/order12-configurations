"""Independent check using the row span of squared linear forms.

No nullspace or component-flip code is imported. The required input files
are the augmentation list and the raw switched tables before isomorphism.
"""
import sys
from itertools import combinations,product
from pathlib import Path
from collections import Counter,defaultdict

if not __debug__: raise RuntimeError('enable assertions')
here=Path(__file__).resolve().parent
base=Path(sys.argv[1]) if len(sys.argv)>1 else here/'build'
P=[v for v in product(range(3),repeat=4) if any(v) and v[next(i for i,a in enumerate(v)if a)]==1]
U=set(range(40))
H=[frozenset(i for i,y in enumerate(P) if sum(a*b for a,b in zip(x,y))%3==0) for x in P]
L=sorted({h&k for h,k in combinations(H,2)},key=sorted)
assert len(L)==130 and all(len(l)==4 for l in L)
def in_span(X):
    # Coordinate vector at x in span of restrictions of f^2 is
    # equivalent to its vanishing on all ternary relations.
    I=sorted(X)
    piv={}
    def reduce(s):
        s=list(s)
        for k,r in piv.items():
            if s[k]:s=[(z-s[k]*b)%3 for z,b in zip(s,r)]
        return s
    for h in H:
        t=reduce(int(i not in h) for i in I)
        if any(t):
            j=next(k for k,z in enumerate(t)if z)
            piv[j]=[(a*t[j])%3 for a in t]
    return lambda A: not any(reduce(int(i in A) for i in I))

def switched(X,x,y):
    S=U-X
    meet,=[l&S for l in L if x in l and y in l]
    assert meet
    rest=[l&S for l in L if (x in l)!=(y in l)]
    assert len(rest)==24 and all(rest)
    assert all(sum(p in r for r in rest)==2 for p in S-meet)
    names={p:1<<i for i,p in enumerate(sorted(S|{x,y}))}
    def encode(rows):
        return tuple(sorted(sum(names[p]for p in r)for r in rows if len(r)>1))
    fixed=[l&S for l in L if x not in l and y not in l]+[meet|{x,y}]
    ordinary=encode(l&names.keys() for l in L)
    out=set()
    def search(rem,used):
        if not rem:
            if len(used)==12:
                out.add(encode(fixed+[r|{x if j in used else y}for j,r in enumerate(rest)]))
            return
        p=min(rem)
        for j,r in enumerate(rest):
            if p in r and r<=rem:search(rem-r,used|{j})
    # simultaneous interchange of the two centers permits fixing one
    # of the original x-lines at x. Include both orientations here.
    search(S-meet,set())
    assert ordinary in out
    a,b=names[x],names[y]
    def swap(t):
        return tuple(sorted(k^(a|b) if bool(k&a)!=bool(k&b) else k for k in t))
    assert {swap(t) for t in out}==out
    def normalized(t):return min(t,swap(t))
    return {normalized(t) for t in out},normalized,normalized(ordinary)

census={}
for row in (here/'census.txt').read_text().splitlines():
    if row.startswith('case '):
        mask,x,y,n,b=map(int,row.split()[1:]);census[mask]=x,y,n,b
    elif row.startswith('no pair '):census[int(row.split()[2])]=None
raw=defaultdict(list)
for row in (base/'for26.in').read_text().splitlines():
    x,i,n,*t=map(int,row.split())
    assert n==len(t) and i==len(raw[x])
    raw[x].append(tuple(t))
counts=Counter()
keep=set()
masks=[int(t.split()[1])for t in (base/'upto14.txt').read_text().splitlines()if t.startswith('14 ')]
assert len(set(masks))==len(masks)==2659
for m in masks:
    X={i for i in U if (m>>i)&1}
    assert len(X)==14 and sum(1<<i for i in X)==m
    planes=[h for h in H if not h&X]
    if not planes:counts['outside']+=1;continue
    test=in_span(X)
    if any(test([x])for x in X):counts['zero']+=1;continue
    pairs={frozenset(z) for z in combinations(X,2)if test(z)}
    if max(Counter(p for t in pairs for p in t).values(),default=0)>1:
        counts['repeat']+=1;continue
    keep.add(m)
    if pairs:
        x,y,n,b=census[m]
        assert frozenset([x,y]) in pairs and n==len(pairs)
        tables,norm,basecase=switched(X,x,y)
        assert len(raw[m])==b and ({norm(t)for t in raw[m]}|{basecase})==tables
        counts["also_ordinary"]+=sum(norm(t)==basecase for t in raw[m])
        counts['switched']+=1
        counts['raw']+=b
    else:
        assert census[m] is None and len(planes) in (1,2)
        counts['unswitched-'+str(len(planes))]+=1
        if len(planes)==2:
            v,w=planes
            extra=U-X-v-w
            common=v&w
            assert len(common)==4 and len(extra)==4
            layers=sorted(len(h&extra) for h in H if common<=h and h not in planes)
            rank4=not any(extra<=h for h in H)
            assert rank4==(m in (137482218327,26048868699))
            print(m,'extra',sorted(extra),'layers',layers,'independent',rank4)
assert keep==set(census) and set(raw)=={m for m in census if census[m]}
print('checked',len(masks),'masks',dict(sorted(counts.items())))
