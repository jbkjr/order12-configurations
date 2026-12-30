"""Check the paper's deletion table, grid witnesses and exceptional plane coordinates."""
from pathlib import Path
import gzip, itertools as it
from collections import Counter
if not __debug__:raise RuntimeError("assertions required")
here=Path(__file__).resolve().parent
file=here/'orbits/upto15.txt.gz'
if not file.exists():file=here.parents[2]/'verify/s72-25-pairs/fixtures/upto15.txt.gz'
V=[v for v in it.product(range(3),repeat=4)if any(v)and next(i for i in v if i)==1]
U=set(range(40))
def indices(mask):return {i for i in U if mask>>i&1}
def mask(E):return sum(1<<i for i in E)
planes=[{i for i,v in enumerate(V)if sum(x*y for x,y in zip(v,t))%3==0}for t in V]
lines={frozenset(h&k)for h,k in it.combinations(planes,2)}
assert len(lines)==130 and len(set(map(frozenset,planes)))==40
joins={tuple(sorted(p)):l for l in lines for p in it.combinations(l,2)}
def join(i,j):return joins[tuple(sorted([i,j]))]
def classify(X):
    if any(X<=h for h in planes):return 'plane'
    coords=[V[x] for x in sorted(X)]
    def reduce(v):
        for j,u in pivots.items():
            v=[(a-v[j]*b)%3 for a,b in zip(v,u)]
        return v
    pivots={}
    for i,j in it.combinations_with_replacement(range(4),2):
        q=reduce([x[i]*x[j]%3 for x in coords])
        if any(q):
            k=next(k for k,u in enumerate(q)if u)
            pivots[k]=[(v*q[k])%3 for v in q]
    # Unit vectors modulo the space of evaluations of all quadratics.
    z=[reduce([int(i==j)for j in range(len(X))])for i in range(len(X))]
    if any(not any(v)for v in z):return 'zero'
    if any(z.count([(-x)%3 for x in v])>=2 for v in z):return 'repeated'
    return 'remaining'
groups={}
for line in gzip.decompress(file.read_bytes()).decode().splitlines():
    k,m=map(int,line.split())
    assert m.bit_count()==k
    groups.setdefault(k,[]).append(m)
expected=[[1,1,1,0,0,0],[2,1,1,0,0,0],[3,2,2,0,0,0],[4,4,3,1,0,0],[5,6,3,3,0,0],[6,12,4,8,0,0],[7,23,4,19,0,0],[8,47,3,41,2,1],[9,94,3,86,4,1],[10,201,2,180,15,4]]
for j in range(1,11):
    c=Counter(classify(indices(m))for m in groups[j])
    row=[j,sum(c.values()),*[c[k]for k in ('plane','zero','repeated','remaining')]]
    assert row==expected[j-1]
    print(*row)
    if j==5:print('five nonspanning',*[m for m in groups[j]if classify(indices(m))=='plane'])
def grid(m,b):
    S=U-indices(m)
    L=indices(b)
    assert L in lines and len(L&S)==2
    A,B=[H-L for H in planes if L<=H and H-L<=S]
    E=S-L-A-B
    assert len(E)==7
    for p in sorted(E):
        for q,r in it.combinations(sorted(E-{p}),2):
            if (join(p,q)&L)|(join(p,r)&L)==L-S and all(not (join(p,x)&(A|B))for x in {q,r}|(L&S)):
                return (p,q,r)
    for w in it.combinations(sorted(E),4):
        if all(not(join(i,j)&(A|B)) and len(join(i,j)&set(w))==2 for i,j in it.combinations(w,2)):
            return w
    raise AssertionError((m,b))
masks=[59263,2927763735,3061981463,4311759295,70330148127,104689853727,137457969047,274928464151,584728060191,584744837399]
grid_rows=[]
for m in masks:
    assert m in groups[13]
    S=U-indices(m)
    for l in sorted(lines,key=mask):
        if len(l&S)==2 and sum(l<=h and h-l<=S for h in planes)>=2:
            grid_rows.append([m,mask(l),*grid(m,mask(l))])
            print('grid',*grid_rows[-1])
assert grid_rows==[[59263,7169,28,29,34],[2927763735,1145044996,12,21,35,39],[3061981463,1145044996,12,21,35,39],[4311759295,1352,18,20,28],[4311759295,4674,16,19,38],[70330148127,7169,5,6,9],[104689853727,7169,5,6,9],[137457969047,2244,29,25,32],[274928464151,1146884,33,29,34],[584728060191,1145044996,24,25,28],[584744837399,1145044996,27,25,28]]
cols=((0,1,1,0),(0,1,1,2),(0,1,2,0),(1,2,2,1))
def col(x):
    t=[sum(x[j]*cols[j][i]for j in range(4))%3 for i in range(4)]
    return V.index(tuple(a*next(b for b in t if b)%3 for a in t))
assert len({col(x)for x in V})==40
assert mask({col(x)for x in V if x.count(0)==2})==209871159
print('tetrahedron basis maps weight two to mask 209871159')
remaining=[159605143,209871287,310438175,327311671,2764185887,3032621335,3267502367,4311757311,4311759327,9806438807,17255653727,17255653847,17792524631,25786835223,34670272823,34670666039,51590096151,51850010935,58032414999,68761969015,68765754167,155231330591,275062743351,554126307615,584425955639,721571833111,910583423255]
assert len(set(remaining))==27 and set(remaining)<=set(groups[13])
shapes=0
answers=Counter()
for m in remaining:
    S=U-indices(m)
    for H in planes:
        assert len(S&H)<=11
        if len(H-S)!=3:continue
        for L in lines:
            if not H-S<=L:continue
            assert L<=H and len(L&S)==1
            shapes+=1
            for H2 in planes:
                if H2==H or not L<=H2:continue
                layer=(H2-L)&S
                if layer and any(layer|(L&S)<=q for q in lines):
                    answers[m,mask(L),tuple(sorted(layer))]+=1
assert shapes==54
assert answers==Counter({(4311759327,113,(9,10)):2,(4311759327,1352,(5,9)):2,(4311759327,4674,(5,10)):2})
print('54 layer tests including singleton possibilities',dict(answers))
