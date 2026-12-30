"""Build projected ten-line and thirteen-line partitions on the three surviving 27-sets."""
from itertools import combinations,product

if not __debug__:
    raise RuntimeError('assertions required')
V=[v for v in product(range(3),repeat=4) if any(v) and next(x for x in v if x)==1]
def bits(t):
    while t:
        b=t&-t
        yield b.bit_length()-1
        t^=b
def mask(J):return sum(1<<j for j in J)
H=[mask(i for i,v in enumerate(V)if sum(a*b for a,b in zip(v,u))%3==0) for u in V]
L=sorted({a&b for a,b in combinations(H,2)})
index={l:i for i,l in enumerate(L)}
assert len(L)==130 and all(l.bit_count()==4 for l in L)

def partitions(D,n):
    inc=[[j for j,d in enumerate(D) if d>>i&1 and d.bit_count()>=2]for i in range(27)]
    order=sorted(range(27),key=lambda i:-len(inc[i]))
    limit=4 if n==10 else 3
    usable=[[j for j in t if D[j].bit_count()<=limit]for t in inc]
    def visit(left,used,m):
        if not left:
            if not m:yield used
            return
        if not m<=left.bit_count()<=m*limit:return
        for a in order:
            if left>>a&1:break
        for j in usable[a]:
            if left&D[j]==D[j]:yield from visit(left^D[j],used|(1<<j),m-1)
        if len(inc[a])<13:yield from visit(left^(1<<a),used,m-1)
    yield from visit((1<<27)-1,0,n)

def process(X,G,decks):
    xs=set(bits(X))
    visible=list(bits(((1<<40)-1)^X))
    D=[mask(i for i,x in enumerate(visible) if l>>x&1)for l in L]
    assert min(D)>0 and len(visible)==27
    assert all(sum(d>>i&1 for d in D)==13 for i in range(27))
    I=[i for i,d in enumerate(D) if d.bit_count()>=2]
    assert len({D[i]for i in I})==len(I)
    named={mask(j for j in I if L[j]>>x&1):x for x in xs}
    assert len(named)==13 and any(not X&h for h in H)
    # Explicitly check each induced line map. Completeness of the group
    # supplied by the linear-map generator is not needed for soundness.
    maps=[]
    for p in G:
        assert sorted(p)==list(range(40)) and {p[x] for x in xs}==xs
        maps.append([index[mask(p[j] for j in bits(l))] for l in L])
    outer=list(partitions(D,10))
    inner=list(partitions(D,13))
    assert len(set(outer))==len(outer)
    assert len(set(inner))==len(inner) and set(named)<=set(inner)
    # Keep only a subset that must contain some actual new point.
    # For two of the masks a triple trace is fixed by all the proposed maps.
    label={137481169751:93,26048737627:6}.get(X)
    if label is not None:
        assert D[label].bit_count()==3 and all(p[label]==label for p in maps)
        def need(q):return bool(q>>label&1)
    else:
        assert sum(d.bit_count()==1 for d in D)==13
        def need(q):return 13-q.bit_count()<=3
    remaining={q for q in inner if need(q) and q not in named}
    raw=len(remaining)
    reps=[]
    for q in inner:
        if q not in remaining:continue
        T=list(bits(q))
        images={mask(p[j]for j in T)for p in maps}
        assert q in images and images<=remaining
        remaining-=images
        reps.append(T)
    assert not remaining
    with open(f"build/{X}.in","w")as f:
        print(*D,file=f)
        for t in sorted(tuple(bits(q)) for q in outer):print(10,len(t),*t,file=f)
        for n,t in enumerate(reps):
            print(13,len(t),*t,file=f)
            B=((1<<27)-1)^sum(D[j]for j in t)
            blocks=[D[i]+((1<<27) if i in t else 0) for i in I]+[(1<<27)|(1<<j) for j in bits(B)]
            assert len(set(blocks))==len(blocks)
            incidence=[0]*28
            for l in blocks:
                assert 2<=l.bit_count()<=4
                for y in bits(l):
                    assert not incidence[y]&l
                    incidence[y]|=l^(1<<y)
            assert all(a==((1<<28)-1)^(1<<i) for i,a in enumerate(incidence))
            print(X,n,len(blocks),*blocks,file=decks)
    print('mask',X,'maps',len(maps),'outer',len(outer),'inner',len(inner),'original',len(named),'required nonoriginal',raw,'representatives',len(reps),flush=True)
    assert (len(outer),len(inner),len(reps))==expected_counts[X]

expected_counts={137481169751:(19694,162143,590),26048737627:(22770,345583,1999),
                 137758794071:(15288,309231,5545)}
if __name__=='__main__':
    with open('build/stabilizers')as f,open('build/test28forced.in','w')as decks:
        for expected in expected_counts:
            X,n=map(int,next(f).split())
            assert X==expected
            process(X,[list(map(int,next(f).split()))for _ in range(n)],decks)
        assert not f.read().strip()
