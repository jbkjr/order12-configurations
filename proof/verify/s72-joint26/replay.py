"""Replay complete or sampled cover records from fresh decks and C++ sources."""
from pathlib import Path
import os
from collections import defaultdict
import subprocess as sp
from reconcile import COUNT,LAST,MID,HERE,V,check_inputs,wide,retained,full,controls,summary
import sys
if not __debug__:raise RuntimeError("assertions required")
def tested(args,src=None):
    p=sp.run(['nice','-n','18',*map(str,args)],text=True,input=src,stdout=sp.PIPE,check=True)
    return p.stdout.splitlines()

def invoke(mask,inputs,out,rows):
    f=(inputs/f'{mask}.in').read_text()
    old=f.splitlines()
    base=[old[0]]+[z for z in old[1:]if z.startswith('10 ')]
    items=[z for z in old[1:]if z.startswith('13 ')]
    assert len(items)==COUNT[mask] and len(items)+len(base)==len(old)
    groups=defaultdict(list)
    for i,line in rows.items():
        fields=line.split()
        groups[tuple(fields[1:4])].append(i)
    done={}
    (out/str(mask)).mkdir()
    for (method,cap,k),ids in sorted(groups.items()):
        for start in range(0,len(ids),12):
            I=ids[start:start+12]
            if method=='classic':
                lines=tested([out/'solve',0,len(I),cap,k,1],'\n'.join(base+[items[i]for i in I])+'\n')
            else:
                assert method=='wide' and int(k)==1
                lines=tested([out/'dense','wide',cap,*I],f)
            chunk=[]
            for off,(i,s) in enumerate(zip(I,lines,strict=True)):
                if method=='classic':
                    j,data=s.split(' ',1)
                    assert int(j)==off
                    actual=retained(f'{cap} {k} {i} {data}')
                else:actual=wide(s,i,int(cap))
                assert i not in done and actual==rows[i],(mask,i,actual,rows[i])
                done[i]=actual
                chunk.append(actual)
            (out/str(mask)/f'{method}-{cap}-{k}-{start}').write_text('\n'.join(chunk)+'\n')
            if len(done)%120==0:print(mask,len(done),'rechecked',flush=True)
    assert done==rows
    print('PASS',mask,len(done),summary(mask,done),flush=True)

def main():
    controls()
    mode=sys.argv[1]
    assert mode in ('replay','spot')
    inputs=Path(sys.argv[2]).resolve()
    out=Path(sys.argv[3]).resolve()
    check_inputs(inputs)
    out.mkdir(parents=True)
    for kind,src in [('solve',V/'s72-inner26/solve.cpp'),('dense',V/'s72-fast26/dense.cpp')]:
        tested([os.environ.get('CXX','c++'),'-O3','-std=c++20','-Wall','-Wextra','-Werror',src,'-o',out/kind])
    for x in tuple(map(int,sys.argv[4:]))or tuple(COUNT):
        if mode in ('replay','spot'):
            p=HERE/f'{x}.records'
            rows={i:s for i,s in enumerate(p.read_text().splitlines())}
            assert full(x,rows)==p.read_text()
            if mode=='spot':
                keys=[0,5,148,5398,5402] if x==MID else [0,100,5130,5246]
                rows={i:rows[i]for i in keys}
                print('SPOT ONLY',x,keys,flush=True)
        invoke(x,inputs,out,rows)
if __name__=='__main__':main()
