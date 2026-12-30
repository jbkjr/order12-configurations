"""Join the three finite comparisons, including every original table ID."""
from collections import Counter
from pathlib import Path
if not __debug__:raise RuntimeError("assertions required")
B=Path("build")
def read(file):
    return [tuple(map(int,w.split())) for w in (B/file).read_text().splitlines()]

def check(raw,maps,reps,proof):
    assert len(raw)==len(maps)==131
    assert len(reps)==len(proof)==94
    base={}
    for n,(t,m) in enumerate(zip(raw,maps,strict=True)):
        a,X,size,k,new=m
        assert a==n and X==t[0] and size==29 and 0<=k<=n and new==int(k==n)
        assert t[2]==len(t)-3
        if new:base[n]=(n,29,*t[2:])
        assert k in base
    assert list(base.values())==reps
    counts=Counter();total=0
    for t,k in zip(proof,base,strict=True):
        assert t[0]=='representative' and int(t[1])==k and t[-1]=='EXCLUDED'
        z=int(t[t.index('resolutions')+1])
        assert z==sum(int(r.split('=')[1]) for r in t if r.startswith('failed@'))
        counts[bool(z)]+=1
        total+=z
    return counts[False],counts[True],total

raw=read('for27.in')
maps=read('maps.txt')
reps=read('reps.in')
proof=[r.split()for r in (B/'verdicts.txt').read_text().splitlines() if r.startswith('representative ')]
keys=[]
left=set()
for line in (B/'census.txt').read_text().splitlines():
    if line.startswith('no pair '):left.add(int(line.split()[2]))
    if line.startswith('case '):
        _,x,_,_,_,d=line.split()
        keys.extend((int(x),k)for k in range(int(d)))
assert left=={137481169751,26048737627,137758794071}
assert keys==[t[:2] for t in raw] and len(set(x for x,k in keys))==17
print("single root / additional roots / first resolutions",*check(raw,maps,reps,proof))
for broken in (proof[1:],proof[:-1]+[proof[0]],proof[:-1]+[proof[-1][:-1]+['OPEN']]):
    try:check(raw,maps,reps,broken)
    except AssertionError:pass
    else:raise AssertionError('incomplete verdicts accepted')
print("all indices matched, three controls rejected")
def audit_inserted():
    total=0
    for X,n in [(137481169751,590),(26048737627,1999),(137758794071,5545)]:
        logs=(B/f'{X}.log').read_text().splitlines()
        assert len(logs)==n+1 and logs[-1].endswith(" open 0")
        counted=0
        for idx,l in enumerate(logs[:-1]):
            i,rows,first,sz,*rest=l.split()
            assert int(i)==idx and int(rows)>0
            alive=int(sz)
            for q in rest:
                line,cnt=q.split(':')
                assert line!=first and 0<=int(cnt)<=alive
                alive=int(cnt)
            assert alive==0
            counted+=int(sz)
        assert f'resolutions {counted} ' in logs[-1]
        total+=counted
    print("insertions",590+1999+5545,"first resolutions",total)
    assert total==446258
audit_inserted()
def compare_alt(path):
    import hashlib
    text=Path(path).read_text().splitlines()
    digest=hashlib.sha256((B/'test28forced.in').read_bytes()).hexdigest()
    assert text[0].split()[0]==digest
    own={}
    for x in (137481169751,26048737627,137758794071):
        for row in (B/f'{x}.log').read_text().splitlines()[:-1]:
            i,n,r,m,*_=map(str,row.split())
            own[x,int(i)]=int(n),int(r),int(m)
    seen=set()
    for line in text:
        fields=line.split()
        if len(fields)<3 or fields[1]!='case':continue
        x,i=int(fields[0]),int(fields[2])
        assert (x,i) not in seen and fields[-1]=='EXCLUDED'
        seen.add((x,i))
        j=fields.index('partitions')
        n=int(fields[j+1])
        r=int(fields[fields.index('first')+1])
        cnt=int(fields[fields.index('resolutions')+1])
        assert own[x,i]==(n,r,cnt),(x,i,own[x,i],(n,r,cnt))
        assert cnt==sum(int(q.split('=')[1])for q in fields if q.startswith('failed@'))
    assert seen==set(own) and len(seen)==8134
    print("both implementations match on all",len(seen),"candidates")
if __name__=='__main__':
    import sys
    compare_alt(sys.argv[1] if len(sys.argv)>1 else '../s72-27-alt/replay.txt')
