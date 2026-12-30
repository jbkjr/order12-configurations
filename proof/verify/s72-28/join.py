"""Join the simultaneous lifts, identifications, representatives and all verdicts."""
from pathlib import Path
from collections import Counter
from hashlib import sha256

if not __debug__:
    raise RuntimeError("assertions required")

root=Path(__file__).resolve().parents[2]
b=root/'attack/s72-lead/puncture/build'

def rows(name):
    return [tuple(map(int,t.split()))for t in (b/name).read_text().splitlines()]

def groups(name,tag):
    return [t.split() for t in (b/name).read_text().splitlines() if t.startswith(tag+' ')]

def verify(inputs,ids,reps,results):
    assert len(ids)==len(inputs)==1120
    assert len({t[0] for t in inputs})==17
    canonical={}
    for j,(r,mapping) in enumerate(zip(inputs,ids)):
        X,n,m,*blocks=r
        assert n in (30,31,32) and len(blocks)==m
        k,mask,size,orig,fresh=mapping
        assert (k,mask,size)==(j,X,n) and 0<=orig<=k
        assert fresh==int(k==orig)
        if fresh:canonical[k]=(n,m,*blocks)
        assert canonical[orig][:2]==(n,m)
    assert len(canonical)==len(reps)==len(results)==181
    assert [(i,*t) for i,t in canonical.items()]==reps
    count=Counter()
    for row,(i,t) in zip(results,canonical.items()):
        num,m,r=row
        assert (num,m)==(i,t[0]) and r in (1,2,3)
        count[m,r]+=1
    return count

if __name__=='__main__':
    a,h,r=map(rows,['simultaneous.in','compare.txt','reps.in'])
    t=[tuple(map(int,x[1:])) for x in groups('first28.log','verdict')]
    counts=verify(a,h,r,t)
    for n in range(30,33):print(n,*[counts[n,q]for q in (1,2,3)])
    x={t[0]for t in a}
    y={int(t[1])for t in groups('positive.txt','positive')}
    z={int(t[1])for t in groups('positive.txt','residual')}
    assert len(x)==17 and len(y)==16 and len(z)==13 and len(x|y|z)==46
    assert y|z=={int(t[1])for t in groups('simultaneous.txt','residual')}
    print('remaining',*sorted(z))
    for name in ('simultaneous.in','compare.txt','reps.in','first28.log'):
        print(name,sha256((b/name).read_bytes()).hexdigest())
    for wrong in [t[1:],t[:-1]+t[:1],t[:-1]+[(*t[-1][:2],4)]]:
        try:verify(a,h,r,wrong)
        except AssertionError:pass
        else:raise AssertionError('accepted an invalid verdict list')
    print('missing, repeated and unresolved controls rejected')
