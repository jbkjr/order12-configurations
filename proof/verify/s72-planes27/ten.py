from pathlib import Path
from twentynine import *
from simultaneous import encode
keys=[int(x)for x in Path('../s72-unrestricted27/residual.txt').read_text().splitlines()[-1].split()[2:]if int(x) not in (343882738459,209871167)]
assert len(keys)==27
def edges(l,hidden):
    X=4311759327|hidden
    S=2**40-1-X
    main=l&X
    fixed=[q&S for q in L if not(q&main) and (q&S).bit_count()>=2]+[l]
    rest=[q&S for q in L if q!=l and q&main and (q&S).bit_count()>=2]
    # A visible line with two off-base points forces a color; singletons
    # still need the unused colors incident to each endpoint.  Each center
    # is on the common base, so every pair with a center is forced.
    layers=[s&S&~l for s in H if l&~s==0]
    layers.sort(key=int.bit_count,reverse=True)
    assert [s.bit_count()for s in layers]==[9,9,6,0]
    colors=[1<<i for i in bits(main)]
    def choices(g):
        D=sorted(q for q in rest if q&g)
        assert all(q&g==q for q in D)
        def assign(i,C):
            if i==len(D):
                yield tuple(C+[r|(1<<v) for v in bits(g) for r in colors if not any(q&r and q>>v&1 for q in C)])
                return
            for r in colors:
                if all(not(q&r and q&D[i])for q in C):
                    yield from assign(i+1,C+[D[i]|r])
        return list(assign(0,[]))
    opts=[choices(g)for g in layers]
    assert len(opts[0])==6
    print('base',l,'layer counts',*[len(z)for z in opts])
    T=S|l
    for c in product(opts[0][:1],*opts[1:]):
        D=fixed+list(sum(c,()))
        if any(sum(bool(q>>v&1)for q in D)>13 for v in bits(main)):continue
        for v in bits(T):
            inc=[z^(1<<v) for z in D if z>>v&1]
            assert len(inc)<=13 and all(sum(bool(z>>p&1) for z in inc)==1 for p in bits(T^(1<<v)))
        assert len(D)+sum(13-sum(bool(q>>v&1)for q in D)for v in bits(T))==130
        yield sorted(sum(1<<i for i,v in enumerate(bits(T))if z>>v&1)for z in D)


f=open('build/K28','w')
j=0
cases=set()
shapes=0
for X in keys:
 S=2**40-1-X
 for h in H:
    if (h&X).bit_count()!=3:continue
    l=next((z for z in L if h&X&~z==0),None)
    if l is None:continue
    A=l&S
    layers=[u&S&~l for u in H if u!=h and l&~u==0]
    assert sum(z.bit_count()for z in layers)==17
    choices=[q for q in layers if any((A|q)&~v==0 for v in L)]
    shapes+=1
    if choices:
       assert len(choices)==1 and X==4311759327 and choices[0].bit_count()==2
       cases.add((l,choices[0]))
assert shapes==54 and len(cases)==3
for l,hidden in sorted(cases):
    print('axis',l,'off-arc positions',bits(hidden))
    for row in edges(l,hidden):
       print(j,28,len(row),*row,file=f);j+=1
print('all',j)
f.close()
