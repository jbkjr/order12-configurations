"""Reduce 28-point candidates by lifting disjoint opposite pairs simultaneously."""
from twentynine import V,L,H,negate,bits,qeval,dot,kernel,null,product,combinations,Counter
from itertools import chain

def basis(X,P):
    ends=sum((1<<i)+(1<<j) for i,j in P)
    eq=[qeval(V[i]) for i in bits(X^ends)]
    eq+=[tuple((a-b)%3 for a,b in zip(qeval(V[i]),qeval(V[j]))) for i,j in P]
    B=kernel(eq)
    S=sum(1<<i for i,v in enumerate(V) if any(dot(qeval(v),u)for u in B))
    assert S&X==ends
    return B,S

def orientations(X,i,j):
    a,b=1<<i,1<<j
    I=[l for l in L if l&a and not l&b]
    J=[l for l in L if l&b and not l&a]
    assert len(I)==len(J)==12
    V=I+J
    # Determine component membership by transitive closure of intersections.
    groups=[]
    left=set(V)
    while left:
        seen={min(left)}
        while True:
            new=seen|{l for l in left if any(l&m&~X for m in seen)}
            if new==seen:break
            seen=new
        left-=seen
        groups.append(seen)
    for flags in product([0,1],repeat=len(groups)-1):
        exchange=set(chain.from_iterable(g for f,g in zip((0,)+flags,groups) if f))
        if sum(l in exchange for l in I)*2==len(exchange):
            yield tuple((a|b) if l in exchange else 0 for l in L)

def encode(S,lines):
    rank={j:1<<h for h,j in enumerate(bits(S))}
    return tuple(sorted(sum(rank[j] for j in bits(l&S)) for l in lines if l&S))

def pair_count(S,T):
    counts=[0]*40
    deg=[0]*40
    for l in T:
        for j in bits(l&S):
            if counts[j]&l:return False
            counts[j]|=(l&S)^(1<<j)
            deg[j]+=1
    return all(counts[j]==S^(1<<j) and deg[j]==13 for j in bits(S))

def rec(X,out):
    if any((X&h)==X for h in H):return 'plane'
    I=bits(X)
    f=dict(zip(I,null(X)))
    if not all(map(any,f.values())):return 'zero'
    if any(list(f.values()).count(negate(x))>=2 for x in f.values()):return 'repeat'
    pairs=[(i,j)for i,j in combinations(I,2)if f[i]==negate(f[j])]
    r=10+len(f[I[0]])-12
    assert 0<=r<=2
    if len(pairs)<3-r:
        print("residual",X,r,len(pairs))
        return 'open'
    best=min((basis(X,P)[1].bit_count(),P)for P in combinations(pairs,3-r))
    m,P=best
    B,S=basis(X,P)
    assert len(B)==3 and 30<=m<=32
    J=((1<<40)-1)^X
    J|=S
    valid=0
    tables=set()
    options=[list(orientations(X,i,j))for i,j in P]
    for switches in product(*options):
        T=[l^sum(t)for l,t in zip(L,zip(*switches))]
        if not pair_count(J,T):continue
        valid+=1
        assert pair_count(S,T)
        assert all((l&S).bit_count()!=1 for l in T)
        tables.add(encode(S,T))
    print("lift",X,"pairs",P,"support",S,"size",m,"options",list(map(len,options)),"valid",valid,"distinct",len(tables))
    assert tables
    for T in sorted(tables):
        print(X,m,len(T),*T,file=out)
    return 'size'+str(m)

if __name__=="__main__":
    assert __debug__
    stats=Counter()
    with open("build/simultaneous.in","w") as out:
        for row in open("build/upto12.txt"):
            n,X=map(int,row.split())
            if n==12:
                stats[rec(X,out)]+=1
    print(stats)
    assert sum(stats.values())==807
