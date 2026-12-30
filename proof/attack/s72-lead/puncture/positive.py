"""The 40-line test. The clean argument covers all but one trace profile."""
from twentynine import bits,L,null
from itertools import combinations,product
from functools import cache
from collections import Counter

def check(X,x):
    a=1<<x
    vis=((1<<40)-1)^X
    F=[l for l in L if l&a]
    shapes=tuple(sum((l&vis).bit_count()==r for l in F) for r in range(4))
    assert sum(shapes)==13 and sum(i*r for i,r in enumerate(shapes))==28
    assert shapes[3]>=4
    print('positive',X,x,'profile',*shapes)
    if shapes!=(0,2,7,4):
        return 'shape'
    g3=[l for l in F if (l&vis).bit_count()==3]
    singles=[l for l in F if (l&vis).bit_count()==1]
    outside=[l&vis for l in L if not (l&a)]
    assert len(outside)==117 and all(outside)
    # Cover remaining positions by exactly six non-x lines.
    @cache
    def count(T,n):
        if not n:return int(T==0)
        if T.bit_count()<n or T.bit_count()>4*n:return 0
        p=T&-T
        return sum(count(T^u,n-1) for u in outside if u&p and u&T==u)
    def ways(g,h,q):
        left=vis&~(g|h)
        for j,s in enumerate(singles):
            if q>>j&1:left&=~s
        return count(left,6)
    M={(g,h):tuple(ways(g,h,z) for z in range(4)) for g,h in combinations(g3,2)}
    print('pencils',X,*(str(v) for v in M.values()))
    for g in g3:
        H=[h for h in g3 if h!=g]
        for i,j in product(range(3),repeat=2):
            if all(M[min(g,h),max(g,h)][int(b==i)+2*int(b==j)] for b,h in enumerate(H)):
                raise AssertionError((X,x,g,i,j))
    return 'six'

def test(X):
    C=dict(zip(bits(X),null(X)))
    total=tuple(sum(u)%3 for u in zip(*C.values()))
    eligible=[x for x,t in C.items() if t==total]
    if not eligible:
        print('residual',X)
        return 'residual'
    # Maximize the number of triples, breaking ties in lexical order.
    triples=lambda x:sum(1 for l in L if l>>x&1 and (l&~X).bit_count()==3)
    x=max(eligible,key=triples)
    return check(X,x)

if __name__=='__main__':
    assert __debug__
    with open('build/simultaneous.txt') as f:
        inputs=[int(r.split()[1])for r in f if r.startswith('residual ')]
    assert len(set(inputs))==len(inputs)==29
    stats=Counter(map(test,inputs))
    print(stats)
    assert stats=={'residual':13,'shape':12,'six':4}
