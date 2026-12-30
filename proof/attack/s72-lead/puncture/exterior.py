"""Check the 29-point exterior certificates against every possible partition."""
from collections import Counter
from itertools import combinations, product
from pathlib import Path
import json

if not __debug__:
    raise RuntimeError('assertions required')

here=Path(__file__).resolve().parent
points=[v for v in product(range(3),repeat=4) if any(v) and next(z for z in v if z)==1]
def plane(v):
    return sum(1<<i for i,w in enumerate(points) if sum(x*y for x,y in zip(v,w))%3==0)
lines=sorted({plane(v)&plane(w)for v,w in combinations(points,2)})
assert len(lines)==130 and all(l.bit_count()==4 for l in lines)

def bits(x):
    while x:
        yield (x&-x).bit_length()-1
        x &= x-1

def read(which,rows):
    path=here/'prices'/([f'd{which}-base.json',f'price{which}.json'][int(which>=2)])
    data=json.loads(path.read_text())
    if which<=1:
        costs={tuple(map(int,k.split(','))):[v]for k,v in data.items()}
        assert set(costs)<=set(rows)
        return {k:costs.get(k,[0])for k in rows}
    vectors=data['charges']
    lookup={(i,j):h for i,j,h in data['row']}
    assert len(lookup)==len(data['row']) and set(lookup)==set(rows)
    assert all(set(lookup.values())==set(range(len(v)))for v in vectors)
    return {k:[v[j]for v in vectors]for k,j in lookup.items()}

def exterior(s,X):
    V=((1<<40)-1)^X
    assert V.bit_count()==29
    I=[i for i,l in enumerate(lines)if (l&V).bit_count()>=2]
    sizes={i:(lines[i]&V).bit_count()for i in I}
    disjoint=[(i,j)for i,j in combinations(I,2)if not lines[i]&lines[j]&V]
    total={(-1,-1):128,**{(i,i):13-sizes[i]for i in I},**dict.fromkeys(disjoint,1)}
    v=read(s,total)
    r=len(v[-1,-1])
    assert r==(1,1,42,8)[s]
    budgets=[sum(total[k]*v[k][j]for k in total)for j in range(r)]
    assert min(budgets[:-1],default=0)>=0 and budgets[-1]<0
    # Pack the r prices in base 2^64. With one positive offset per digit
    # every final total lies strictly between 0 and the base. Decoding
    # the ordinary sum gives exactly the r separate signed totals.
    assert all(type(z)==int and abs(z)<2**52 for w in v.values()for z in w)
    offset=2**62
    assert (1+13+78)*2**52<offset
    def pack(seq):
        return sum(x<<(64*k)for k,x in enumerate(seq))
    prices={k:pack(w)for k,w in v.items()}
    for i,j in disjoint:prices[j,i]=prices[i,j]
    shift=pack([offset]*r)
    targets=list(bits(X))
    star={x:sum(1<<i for i in I if lines[i]>>x&1)for x in targets}
    # For each originally deleted point x the singleton lines through x
    # have distinct visible endpoints. They can all be matched to any
    # available singleton slots with those endpoints.
    single={x:sum(l&V for l in lines if (l>>x&1) and (l&V).bit_count()==1) for x in targets}
    blank={x:sum(not (l&V) for l in lines if l>>x&1) for x in targets}
    incident={a:[i for i in I if lines[i]>>a&1]for a in bits(V)}
    pivots=sorted(incident,key=lambda a:-len(incident[a]))
    assert all(1<=len(t)<=13 for t in incident.values())
    count=Counter()
    mincost=[None]*r
    eliminated=[0]*r
    passed=[0]*r
    # For a leaf, first check whether the restoration lemma already applies.
    def visit(left,chosen,singletons,slots):
        if not left:
            count['all']+=1
            if any((chosen&star[x]).bit_count() + (singletons&single[x]).bit_count()
                   + min(slots,blank[x])>=12 for x in targets):
                count['restore']+=1
                return
            ids=list(bits(chosen))
            score=shift+prices[-1,-1]+sum(prices[i,i]for i in ids)
            score+=sum(prices[i,j]for i,j in combinations(ids,2))
            for j,B in enumerate(budgets):
                p=(score&((1<<64)-1))-offset
                score>>=64
                assert p>=0,(s,j,ids,p)
                passed[j]+=1
                if mincost[j] is None or p<mincost[j]:mincost[j]=p
                if p>B:
                    eliminated[j]+=1
                    return
            raise AssertionError('partition left over after negative budget')
        if left.bit_count()>slots*4:return
        a=next(i for i in pivots if left>>i&1)
        if len(incident[a])<13:
            visit(left^(1<<a),chosen,singletons|(1<<a),slots-1)
        for i in incident[a]:
            b=lines[i]&V
            if b&left==b:
                visit(left^b,chosen|(1<<i),singletons,slots-1)
    visit(V,0,0,13)
    assert count['all']==[64717,67984,48813,80797][s]
    assert sum(eliminated)+count['restore']==count['all']
    assert passed[-1]>0 and min(mincost)>=0
    print('case',s,'mask',X,'features',len(total),'partitions',count['all'],'restorable',count['restore'])
    for j,B in enumerate(budgets):
        print('step',j+1,'live',passed[j],'minimum',mincost[j],'budget',B,'delete',eliminated[j])
    print('verified',s,flush=True)

if __name__=='__main__':
    import sys
    cases=(4311756567,4311754047,2238839,4311757215)
    if len(sys.argv)>1:
        assert len(sys.argv)==2
        with open(sys.argv[1]) as census:
            assert cases==tuple(int(line.split()[1]) for line in census if line.startswith('geometry '))
    for i,x in enumerate(cases):
        exterior(i,x)
