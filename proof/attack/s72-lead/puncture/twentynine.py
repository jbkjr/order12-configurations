from itertools import product, combinations
from collections import Counter, defaultdict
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
def qeval(x):
    return tuple(a*b%3 for i,a in enumerate(x)for b in x[i:])
def kernel(A):
    B=[list(a) for a in A];n=len(B[0]);p=[]
    for j in range(n):
        k=len(p);i=next((i for i in range(k,len(B)) if B[i][j]),None)
        if i is None:continue
        p.append(j);B[k],B[i]=B[i],B[k]
        B[k]=[x*B[k][j]%3 for x in B[k]]
        for i,row in enumerate(B):
            if i!=k and row[j]:B[i]=[(x-row[j]*y)%3 for x,y in zip(row,B[k])]
    return [tuple(int(t==j)if t not in p else -B[p.index(t)][j]%3 for t in range(n))for j in range(n)if j not in p]
def support(X):
    K=kernel([qeval(V[i])for i in bits(X)])
    C=[tuple(dot(qeval(v),z)for z in K)for v in V]
    S=sum(1<<i for i,t in enumerate(C)if any(t))
    return K,C,S

def negate(v):return tuple((-a)%3 for a in v)
def inspect(s,X):
    if any((X&h)==X for h in H):return 'affine'
    coords=null(X)
    if not all(map(any,coords)):return 'zero'
    if any(coords.count(negate(q))>=2 for q in coords):return 'repeat'
    I=bits(X)
    for i,j in combinations(range(s),2):
        if coords[i]==negate(coords[j]):
            K,T,Z=support(X ^ (1<<I[i]) ^ (1<<I[j]))
            assert T[I[i]]==T[I[j]] and any(T[I[i]])
            print('pair',X,I[i],I[j],len(K),Z.bit_count())
            assert len(K)==3 and Z.bit_count()==30
            return 'lift'
    K,C,Z=support(X)
    assert len(K)==2 and Z.bit_count()==24
    h=max(H,key=lambda h:(X&h).bit_count())
    assert (X&h).bit_count()==8
    m,=[l for l in L if (X&~h)&l==(X&~h)]
    assert m&~h==X&~h
    assert Z==((1<<40)-1)^(h|m)
    print('geometry',X,h,m,'visible directions',bits(h&~X))
    return 'geometry'
if __name__=='__main__':
    assert __debug__
    stats=Counter()
    for y in open('build/upto11.txt'):
        s,X=map(int,y.split())
        if s==11:stats[inspect(s,X)]+=1
    print(stats)
    assert sum(stats.values())==402 and stats['lift']==stats['geometry']==4
