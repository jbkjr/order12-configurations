from twentynine import *
from simultaneous import orientations, pair_count, encode
if not __debug__: raise RuntimeError("assertions required")
def table(X,x,y):
    V=(2**40-1-X)|(1<<x)|(1<<y)
    assert V.bit_count()==28
    answers=set()
    for flips in orientations(X,x,y):
        T=[l^m for l,m in zip(L,flips)]
        if not pair_count(V,T): continue
        z=tuple(d for d in encode(V,T)if d.bit_count()>=2)
        answers.add(z)
    basic=tuple(d for d in encode(V,L)if d.bit_count()>=2)
    assert basic in answers
    answers.remove(basic)
    return sorted(answers)
stats=Counter()
with open("build/for26.in","w")as f:
 for line in open('build/upto14.txt'):
    n,X=map(int,line.split())
    if n!=14:continue
    if all(h&X for h in H):
        stats['hits_all']+=1
        continue
    C=dict(zip(bits(X),null(X)))
    if not all(map(any,C.values())) or any(list(C.values()).count(negate(x))>=2 for x in C.values()):
        stats['initial']+=1
        continue
    P=[(i,j)for i,j in combinations(bits(X),2) if C[i]==negate(C[j])]
    if not P:
        print('no pair',X)
        stats['open']+=1
        continue
    K=[(table(X,x,y),x,y) for x,y in P]
    t,x,y=min(K,key=lambda z:(len(z[0]),z[1:]))
    stats['pair']+=1
    print('case',X,x,y,len(P),len(t))
    for k,v in enumerate(t):print(X,k,len(v),*v,file=f)
print(stats)

assert stats=={'hits_all':2532,'pair':71,'initial':43,'open':13}
