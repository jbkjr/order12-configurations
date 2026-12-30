"""Verify all corresponding partition counts and per-anchor decreases."""
from pathlib import Path
import re
if not __debug__:raise RuntimeError("assertions required")
p=Path(__file__).resolve().parent
primary=p.parent/'s72-planes27'
def check(phase,raw,independent):
    grid=phase=='grid'
    N=108 if grid else 27
    assert len(raw)==N+(2 if grid else 0) and len(independent)==N+2
    assert independent[0]=='exact-cover and paired-root positive and negative controls passed'
    assert independent[-1]==f'excluded {N}'
    total=empty=0
    xid=[s.split()[0]for s in (primary/'build/arcs').read_text().splitlines()]
    for i,(a,b) in enumerate(zip(raw[:N],independent[1:-1],strict=True)):
        t=a.split()
        key,parts,root,covers=map(int,t[:4] if grid else [t[0],t[6],t[8],t[14]])
        assert key==(i if grid else int(xid[i]))
        seq=t[4:] if grid else t[15:-4]
        x=b.split()
        assert x[:2]==['id',str(key)] and x[-1]=='EXCLUDED'
        assert [int(x[j]) for j in (3,10,16)]==[parts,root,covers]
        if not grid:assert int(x[13])==int(t[10])
        drops=[]
        total+=covers
        empty+=not covers
        for s in seq:
            r,d=map(int,s.split(':'))
            assert 0<=d<=covers
            if covers>d:drops.append(f'failed@{r}={covers-d}')
            covers=d
        assert covers==0 and x[17:-1]==drops
    assert (empty,total)==((0,2229654) if grid else (0,2219760))
    return N,empty,total
def main():
 for phase in ('paired','grid'):
    a=(primary/('grids.txt'if phase=='grid'else 'arcs.txt')).read_text().splitlines()
    b=(p/'build'/(phase+'.log')).read_text().splitlines()
    print(phase,check(phase,a,b))
    h=next(i for i,z in enumerate(b)if 'failed@' in z)
    for mutated in [b[:-1], b[:1]+[b[2]]+b[2:], b[:h]+[re.sub('failed@([0-9]+)=','wrong=',b[h])]+b[h+1:], b[:1]+[b[1].replace('EXCLUDED','OPEN')]+b[2:]]:
        try:check(phase,a,mutated)
        except AssertionError:continue
        raise AssertionError('malformed result accepted')
 print('All 135 cover tests agree, eight mutations rejected.')
if __name__=='__main__':main()
