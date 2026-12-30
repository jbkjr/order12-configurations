"""Exhaust the reduction for arbitrary deletions of at most ten points."""
import sys
from itertools import combinations, product
from collections import Counter
if not __debug__:
    raise RuntimeError("assertions required")
V=[x for x in product(range(3),repeat=4) if any(x) and next(y for y in x if y)==1]
def dot(x,y):return sum(a*b for a,b in zip(x,y))%3
H=[sum(1<<i for i,y in enumerate(V)if not dot(x,y))for x in V]
L=sorted(set(x&y for x,y in combinations(H,2)))
assert len(L)==130 and len(H)==40
def bits(x):return [i for i in range(40)if x>>i&1]
def null(X):
    I=bits(X);n=len(I)
    A=[[V[i][a]*V[i][b]%3 for i in I]for a in range(4)for b in range(a,4)]
    k=0;P=[]
    for j in range(n):
        i=next((i for i in range(k,10) if A[i][j]),None)
        if i is None:continue
        A[k],A[i]=A[i],A[k]
        A[k]=[v*A[k][j]%3 for v in A[k]]
        for i in range(10):
            if i!=k and A[i][j]:A[i]=[(a-A[i][j]*b)%3 for a,b in zip(A[i],A[k])]
        P.append(j)
        k+=1
    Q=[j for j in range(n) if j not in P]
    out=[]
    for j in range(n):
        if j in P:out.append(tuple(-A[P.index(j)][h]%3 for h in Q))
        else:out.append(tuple(int(j==h)for h in Q))
    return out

def neg(v):return tuple(-x%3 for x in v)
def mask(I):return sum(1<<j for j in I)
def line(x,y):
    u=mask([x,y])
    return next(l for l in L if (u&l)==u)
def independent(x):
    return not any(x&h==x for h in H)
def repeated(A):
    return any(A.count(neg(v))>=2 for v in A)

# Each set contained in a specified union can be enlarged to it.
def star_or_path(X):
    if X.bit_count()==8:
        # Complete two skew lines to a path with a transversal.
        return 'skew' if any(not (a&b) and (a|b)==X for a,b in combinations(L,2)) else None
    for a,b,c in combinations([l for l in L if (l&X).bit_count()>=3],3):
        u=a|b|c
        if u.bit_count()!=10 or X&~u or not independent(u):continue
        if a&b&c:return 'star'
        if sum(bool(x&y) for x,y in [(a,b),(b,c),(a,c)])==2:return 'path'
    return None

EXCEPTION=mask([0,1,2,4,8,9,10,13,24,32])

def distinguish(X):
    if not independent(X):return 'plane'
    C=null(X)
    if not all(map(any,C)):return 'zero'
    if repeated(C):return 'repeated'
    if any(neg(q) in C for q in C):
        assert X==EXCEPTION, X
        return 'switch'
    if all((X&l).bit_count()<=2 for l in L):
        assert X.bit_count()==10
        return 'cap'
    s=star_or_path(X)
    assert s, X
    return s

def grid():
    X=EXCEPTION
    A=dict(zip(bits(X),null(X)))
    assert A[0]==neg(A[10]) and any(A[0])
    assert all(any(t)for t in A.values()) and not repeated(list(A.values()))
    g=line(0,10)
    assert bits(g)==[0,10,11,12]
    planes=[h for h in H if not g&~h]
    assert len(planes)==4
    inside=next(h for h in planes if bits(h)==list(range(13)))
    planes.remove(inside)
    visible=(1<<40)-1-X
    final=(visible^mask([6,12]))|mask([0,10])
    assert bits(((1<<40)-1)^final)==[1,2,4,6,8,9,12,13,24,32]
    for h in planes:
        assert (h&~g&X).bit_count()==1
        assert all((h>>j&1)==0 for j in [6])
    # The three pairs per endpoint within H do not depend on the assignment.
    for t in [0,10]:
        group=[a for a in L if a!=g and (a>>t&1) and not a&~inside]
        assert sorted(bits(a&visible&final)for a in group)==[[3],[5],[7]]
    print('exception',X,'opposite 0 10, planes',inside,*planes)
    for k in range(8):
        blocks=[]
        for m in L:
            b=m&final
            for j,h in enumerate(planes):
                if (k>>j)&1 and m!=g and not(m&~h) and m&mask([0,10]):
                    b^=mask([0,10])
            if b:blocks.append(b)
        assert Counter(b.bit_count()for b in blocks)=={2:27,3:64,4:36}
        assert all(sum(b>>x&1 for b in blocks)==13 for x in bits(final))
        assert all(sum((b>>x&1)*(b>>y&1)for b in blocks)==1 for x,y in combinations(bits(final),2))
        yield k,tuple(sorted(sum(1<<i for i,x in enumerate(bits(final))if b>>x&1)for b in blocks))

if __name__=='__main__':
    classes=Counter()
    with open(sys.argv[1]) as f:
        for record in f:
            n,X=map(int,record.split())
            assert X.bit_count()==n and 0<X<1<<40
            classes[n,distinguish(X)]+=1
    for n,total in enumerate([1,1,2,4,6,12,23,47,94,201],1):
        d={k:v for (i,k),v in sorted(classes.items()) if i==n}
        assert total==sum(d.values())
        print(n,total,d)
    with open('build/grid30.txt','w') as f:
        for k,rows in grid():print(k,*rows,file=f)
    print('all eight switched tables have the correct sizes and incidences')
