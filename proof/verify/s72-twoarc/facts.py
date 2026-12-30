"""Check the recovery data, the 13-to-10 handoff, and the two resolution logs."""
from generate import L,H,V,bits
from pathlib import Path
import sys

assert __debug__
A,B,T=8598335319,413282587,209871159

def check(X):
    xs=list(bits(X))
    eq=[]
    for j in xs:
        a,b,c,d=V[j]
        r=a*a+b*b+c*c+d*d+(b*c+b*d+2*c*d if X==A else a*b+c*d)
        assert r%3==1
        eq.append(r%3)
    singles={}
    for x in xs:
        singles[x]=tuple(sorted(next(bits(l&~X)) for l in L if l>>x&1 and (l&~X).bit_count()==1))
    subplanes=[h for h in H if not h&X]
    assert len(subplanes)==(2 if X==A else 3)
    if X==A:
        h=8191
        assert h in H and list(bits(X&~h))==[13,23,33]
        assert (X&~h)|(1<<5) in L
        assert all(singles[x]==((3,5,7,12) if x<13 else (5,)) for x in xs)
    else:
        assert all(singles[x]==(2,)for x in xs)
    print('verified coordinate data',X,len(eq),'planes',len(subplanes))
    return singles

def final():
    residual=[tuple(map(int,line.split()[1:]))for line in Path('../s72-28/results.txt').read_text().splitlines()if line.startswith('remaining ')]
    masks,=residual
    assert len(set(masks))==len(masks)==13 and {A,B,T}<=set(masks)
    for x in sorted(set(masks)-{A,B,T}):
        sizes=[(x&h).bit_count()for h in H]
        assert min(sizes)==(3 if x==554126303519 else 2)
        print('residual',x,'min',min(sizes),'max',max(sizes))

def audit():
    # Primary logs use monotonically increasing IDs in each mask.
    counts={}
    for x,n in [(A,103),(B,227)]:
        for i,line in enumerate(Path(f'build/{x}.log').read_text().splitlines()[:-1]):
            j,nrows,anchor,sol,*parts=line.split()
            assert int(j)==i and i<n
            assert (x,i) not in counts
            counts[x,i]=(int(nrows),int(anchor),int(sol))
            z=int(sol)
            for p in parts:
                k,m=map(int,p.split(':'));assert k!=int(anchor) and 0<=m<=z
                z=m
            assert z==0
        assert i+1==n
    # The independent engine rebuilds the outer rows from the 29-traces.
    seen=set()
    for line in Path('build/second.out').read_text().splitlines():
        s=line.split()
        if not s or s[0] not in [str(A),str(B)]:continue
        key=int(s[0]),int(s[2])
        assert key in counts and key not in seen
        seen.add(key)
        assert counts[key]==(int(s[4]),int(s[11]),int(s[17]))
        assert s[-1]=='EXCLUDED'
        assert sum(int(q.split('=')[1])for q in s if q.startswith('failed@'))==counts[key][-1]
    assert len(seen)==len(counts)==330
    print('all 330 joint checks matched')
if __name__=='__main__':
    check(A);check(B)
    final()
    if len(sys.argv)>1:audit()
