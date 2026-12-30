"""Replay and audit the ten first-stage masks and 8599646039.

No cost or elapsed-time threshold can produce an exclusion. The historical
timed sweep is only an optional source of already finished chunks.
"""
from audit import header, here, primary, read, run, verdict
from pathlib import Path
from collections import Counter
import hashlib
import sys

if not __debug__:raise RuntimeError("assertions required")
def digest(s):
    return hashlib.sha256(s.encode()).hexdigest()

def match(root):
    for row in (here/'inputs.sha256').read_text().splitlines():
        expected,name=row.split()
        path=root/Path(name).name
        assert digest(path.read_text())==expected, path

def census(root):
    full=(here.parent/'s72-26'/'census.txt').read_text()
    assert [int(t.split()[2])for t in full.splitlines()if t.startswith('no pair ')]==[x for x,n in header()]
    match(root)

def check_shapes(mask,lines):
    # Output IDs are local to each mask, in generator order.
    prim=Counter()
    for j,s in enumerate(lines):
        i,n=verdict(s)
        assert i==j and n is not None
        prim['total']+=1
        prim['empty']+=not n
        prim['first']+=n
        prim['further']=max(prim['further'],len(s.split())-4)
    return f"{mask} {prim['total']} {prim['empty']} {prim['first']} {prim['further']} {digest(chr(10).join(lines)+chr(10))}"

def repeat(root,x,n):
    original=(root/f'{x}.in').read_text().splitlines()
    allrows=original[:1]+[t for t in original[1:]if t.startswith('10 ')]
    qs=[t for t in original[1:]if t.startswith('13 ')]
    assert len(qs)==n and len(original)==len(allrows)+n
    return allrows,qs

def verify_first(root,x,n,reuse):
    part=root/'part'
    part.mkdir(exist_ok=True)
    for i in range(0,n,500):
        end=min(i+500,n)
        path=part/f'{x}-{i}'
        if reuse:assert path.exists(),path
        if not reuse:
            result=run(root,x,i,end,100000,3)
            tmp=path.with_suffix('.new')
            tmp.write_text('\n'.join(result)+'\n')
            tmp.replace(path)
    status=primary(root,x,n)
    lines=[status[i][1]for i in range(n)]
    out=[i for i in range(n)if status[i][0] is None]
    initial=len(out)
    if out:
        base,qs=repeat(root,x,n)
        for budget,tries in [(350000,6),(1200000,10),(3500000,15)]:
            if not out:break
            path=root/f'pending-{x}.in'
            path.write_text('\n'.join(base+[qs[i]for i in out])+'\n')
            result=run(root,x,0,len(out),budget,tries,path)
            deferred=[]
            for orig,s in zip(out,result,strict=True):
                if s.endswith("OPEN"):deferred.append(orig)
                else:
                    lines[orig]=str(orig)+' '+s.split(' ',1)[1]
                    assert lines[orig].split()[1]==status[orig][1].split()[1]
            out=deferred
    assert not out, (x,'still open',out[:30])
    return check_shapes(x,lines)+' '+str(initial)

def main():
    use=(sys.argv[1]=='--finished')
    assert use or sys.argv[1]=='--fresh'
    root=Path(sys.argv[2]).resolve()
    census(root)
    for x,n in header()[:10]:
        print(verify_first(root,x,n,use),flush=True)
    x,n=header()[-1]
    assert x==8599646039 and n==159
    if use:lines=(here/'last159.txt').read_text().splitlines()
    else:lines=run(root,x,0,n,500000,1)
    assert lines==(here/'last159.txt').read_text().splitlines()
    print(check_shapes(x,lines),0)
    print("additional masks not included:",*(x for x,n in header()[-3:-1]))

if __name__=='__main__':main()
