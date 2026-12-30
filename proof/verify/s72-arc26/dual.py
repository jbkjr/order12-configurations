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
    rest=[l&S for l in L if (x in l)!=(y in l)]
    assert len(rest)==24
    empties=sum(not t for t in rest)
    assert all(sum(p in r for r in rest)==2 for p in S-meet)
    names={p:1<<i for i,p in enumerate(sorted(S|{x,y}))}
    def encode(rows):
        return tuple(sorted(sum(names[p]for p in r)for r in rows if len(r)>1))
    fixed=[l&S for l in L if x not in l and y not in l]+[meet|{x,y}]
    ordinary=encode(l&names.keys() for l in L)
    out=set()
    def search(rem,used):
        if not rem:
            if len(used)<=12<=len(used)+empties:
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


def read(name):return (base/name).read_text().splitlines()
decl={}
for line in read("census"):
 if line.startswith('case '):
    m,x,y,n,b=map(int,line.split()[1:])
    assert m not in decl
    decl[m]=(x,y,n,b)
 elif line.startswith('no pair '):
    m=int(line.split()[2])
    assert m not in decl
    decl[m]=None
raw=defaultdict(list)
for line in read("Kpair.in"):
 m,i,n,*t=map(int,line.split())
 assert i==len(raw[m]) and n==len(t) and t==sorted(set(t))
 raw[m].append(tuple(t))
masks=[int(r.split()[1]) for r in read("upto14.txt") if r.startswith("14 ")]
assert len(masks)==len(set(masks))==2659
counts=Counter()
keep=set()
touched=set()
screen=set()
for m in masks:
 X={i for i in U if m>>i&1}
 assert len(X)==14
 if any(not X&h for h in H):counts['complete']+=1;continue
 test=in_span(X)
 if any(test([i])for i in X):counts['zero']+=1;continue
 pairs={frozenset(p)for p in combinations(X,2) if test(p)}
 if max(Counter(i for p in pairs for i in p).values(),default=0)>1:
    counts['repeat']+=1;continue
 keep.add(m)
 if pairs:
    x,y,n,b=decl[m]
    assert frozenset((x,y))in pairs and n==len(pairs)
    required,norm,original=switched(X,x,y)
    assert len(raw[m])==b and required==({norm(z) for z in raw[m]}|{original})
    counts['paired']+=1
    counts['tables']+=b
 else:
    assert decl[m] is None
    counts['single']+=1
assert keep==set(decl)
assert set(raw)=={k for k,v in decl.items()if v}
assert counts['complete']==127 and counts['paired']==889 and counts['tables']==6659 and counts['single']==500 and counts['zero']+counts['repeat']==1143
basekeys=set()
for z in read("base.in"):
    x,n,k,*b=map(int,z.split())
    assert x not in basekeys
    basekeys.add(x)
    S=sorted(i for i in U if not x>>i&1)
    a=sorted(sum(1<<i for i,v in enumerate(S) if v in l)for l in L if len(l&set(S))>1)
    assert n==len(S)==26 and b==a and k==len(a)
assert basekeys=={k for k,z in decl.items()if z is None}
print("Independent squared-form classification and switches",dict(sorted(counts.items())))
