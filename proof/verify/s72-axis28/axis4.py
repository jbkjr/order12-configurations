"""Three missing directions at a one-visible-point base."""
from geometry import *
def edges(l):
    grids(l)
    main=l&X
    fixed=[q&S for q in L if not(q&main) and (q&S).bit_count()>=2]+[l]
    rest=[q&S for q in L if q!=l and q&main and (q&S).bit_count()>=2]
    # A visible line with two off-base points forces a color; singletons
    # still need the unused colors incident to each endpoint.  Each center
    # is on the common base, so every pair with a center is forced.
    layers=[s&S&~l for s in H if l&~s==0]
    layers.sort(key=int.bit_count,reverse=True)
    assert [s.bit_count()for s in layers]==[9,9,6,3]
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

def classify():
 keys=[l for l in L if (l&S).bit_count()==1 and sum(l&~s==0 and not(s&~l&X) for s in H)>=2]
 assert keys==F
 pos=0
 with open('build/t4.in','w')as out:
    for k in keys:
        data=list(edges(k))
        print('tested',len(data),Counter(map(len,data)))
        for D in data:
            print(pos,31,len(D),*D,file=out)
            pos+=1
 assert pos==756
 print('total',pos)
if __name__=='__main__':classify()
