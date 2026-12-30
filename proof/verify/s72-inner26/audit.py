"""Audit each exact record. OPEN at a limit is never a proof."""
from collections import Counter
from pathlib import Path
import hashlib
import subprocess
import sys

if not __debug__:raise RuntimeError("assertions required")
here=Path(__file__).resolve().parent
def header():
    cases=[]
    for t in (here/'stats.txt').read_text().splitlines():
        row=t.split()
        assert row[11]=='selected'
        cases.append((int(row[0]),int(row[12])))
    assert len(cases)==len(set(x for x,n in cases))==13
    census=[int(l.split()[2]) for l in (here.parent/'s72-26/census.txt').read_text().splitlines() if l.startswith('no pair ')]
    assert [x for x,_ in cases]==census
    return cases
def verdict(t):
    q=t.split()
    if q[-1]=='OPEN':
        return int(q[0]),None
    i,available,root,n=map(int,q[:4])
    assert available>0 and 0<=root<128 and n>=0
    a=n
    for w in q[4:]:
        r,b=map(int,w.split(':'))
        assert 0<=r<128 and r!=root and 0<=b<=a
        a=b
    assert a==0
    return i,n

def read(path,first,stop):
    rows=path.read_text().splitlines()
    assert len(rows)==stop-first
    for j,t in enumerate(rows,first):
        i,n=verdict(t)
        assert i==j
        yield i,n,t

def primary(root,x,N,partial=False):
    got={}
    for a in range(0,N,500):
        stop=min(a+500,N)
        f=root/'part'/f'{x}-{a}'
        if not f.exists() and partial:break
        for i,n,line in read(f,a,stop):got[i]=(n,line)
    return got

def run(root, x, start, stop, budget, tries, input_name=None):
    path=root/(str(x)+'.in') if input_name is None else input_name
    with path.open()as f:
        result=subprocess.run(['nice','-n','18',str(root/'solve'),str(start),str(stop),str(budget),str(tries),'1'],
                              stdin=f,text=True,capture_output=True)
    rows=result.stdout.splitlines()
    assert len(rows)==stop-start, result.stderr[-500:]
    bad=0
    for j,t in enumerate(rows,start):
        i,n=verdict(t)
        assert i==j
        bad+=n is None
    assert result.returncode==(2 if bad else 0),result.stderr[-500:]
    return rows

def main():
    root=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else here/'build'
    for x,N in header()[:10]:
        Q=primary(root,x,N,partial=True)
        opens=[i for i,(n,t)in Q.items()if n is None]
        print(x,len(Q),'of',N,'unfinished',len(opens),'first resolutions excluded',sum(n or 0 for n,t in Q.values()))

if __name__=='__main__':main()
