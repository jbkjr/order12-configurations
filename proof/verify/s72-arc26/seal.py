"""Assemble completed exclusions only. Recompute on prepared tables from a frozen transcript."""
from audit import check,summary,b
from pathlib import Path
from collections import defaultdict
import subprocess as sp,sys,os
if not __debug__:raise RuntimeError("assertions required")
here=b.parent
def core(row):return row.partition(" cpu ")[0]
def read(path):
    return {int(row.split()[0]):row for row in path.read_text().splitlines()}
def keys():
    table=read(b/"expanded")
    base=read(b/"base.in")
    assert set(table)==set(range(6659))
    assert len(base)==500 and not set(base).intersection(table)
    return table,base
def consume(seq,expected,method,limit,frozen,certified):
    assert len(seq)==len(expected)
    for j,row in zip(expected,seq,strict=True):
        i,info,state=check(row)
        assert i==j and j not in certified
        if i in frozen and frozen[i][1] not in ('limit','timeout') and state not in ('limit','timeout'):
            assert info[:3]==frozen[i][0][:3]
        frozen[i]=(info,state)
        if state=='excluded':
            assert int(row.split()[12])<=limit
            certified[i]=method+" "+core(row)

hard={4311759359:2,59391:39,4311759807:108}
def triple(data,frozen):
    lines=iter(data);count=0;total=0
    for k,p in hard.items():
        z=next(lines).split()
        assert int(z[0])==k and z[-2:]==['pairwise_remaining',str(p)]
        assert frozen[k][1]=='pending'
        for i in range(p):
            s=next(lines).split()
            assert s[:2]==['residual',str(i)] and s[2]=='second' and s[4]=='choices'
            root=int(z[8])
            assert root!=int(s[3]) and 0<=int(s[3])<int(z[2])
            used={root,int(s[3])};prev=int(s[5])
            assert prev>0
            total+=prev;count+=1
            for t in s[6:]:
                a,c=map(int,t.split(':'))
                assert 0<=a<int(z[2]) and a not in used and 0<=c<=prev and prev>0
                prev=c;used.add(a)
            assert prev==0
        y=core(next(lines)).split()
        assert y[:2]==['joint_left','0'] and y[4:]==['kept_limits','0','result','excluded']
        i,info,state=check(' '.join(z[:-2]+y[2:-1]+['pending']))
        assert (i,info,state)==(k,*frozen[k])
    assert list(lines)==[] and (count,total)==(149,176)
    print('Joint check',count,'surviving first covers,',total,'possible second choices, none extend')
def controls(lines,frozen):
    for a in [lines[:-1],lines[:1]+lines[2:],lines[:1]+[lines[1].replace(':0',':1')]+lines[2:],
              [lines[0].replace('pairwise_remaining 2','pairwise_remaining 3')]+lines[1:]]:
        try:triple(a,frozen)
        except (AssertionError,StopIteration,ValueError,IndexError):continue
        raise AssertionError("false joint conclusion accepted")
    print('Missing footer, omitted cover, surviving choice and wrong count all rejected')
def assemble(seal):
    table,base=keys();frozen={};good={}
    consume((b/'pairs.log').read_text().splitlines(),list(table),'search',5000000,frozen,good)
    todo=[i for i in table if i not in good]+list(base)
    assert len(todo)==507
    lines=(b/'long/results').read_text().splitlines()
    consume(lines,todo[:len(lines)],'dense',26000000,frozen,good)
    missing=[i for i in todo if i not in good]
    p=b/'adaptive/results'
    if p.exists():
        assert len(lines)==len(todo)
        more=p.read_text().splitlines()
        consume(more,missing[:len(more)],'adaptive',60000000,frozen,good)
    if (b/'triple.log').exists():
        assert set(table.keys()|base.keys())-set(good)==set(hard)
        joint=[core(s) for s in (b/'triple.log').read_text().splitlines()]
        triple(joint,frozen);controls(joint,frozen)
        for row in more:
            k,info,state=check(row)
            if k in hard:
                assert state=='pending' and info[3]==hard[k]
                frozen[k]=(info,'excluded')
                good[k]='triple '+core(row)
    a=summary('paired',table,frozen);c=summary('unpaired',base,frozen)
    if seal:
        assert a+c==0 and len(good)==7159
        with (b/'joint.txt').open('x')as fp:fp.write('\n'.join(joint)+'\n')
        with (b/'closed.txt').open('x')as fp:
            for i in [*table,*base]:print(good[i],file=fp)
def replay():
    table,base=keys();data={**table,**base}
    src=(here/'closed.txt').read_text().splitlines()
    assert len(src)==7159
    jobs=defaultdict(list)
    known={};frozen={}
    for i,s in zip(data,src,strict=True):
        kind,t=s.split(' ',1);j,a,r=check(t)
        assert kind in {'search','dense','adaptive','triple'}
        assert i==j and r==('pending' if i in hard else 'excluded')
        assert (i in hard)==(kind=='triple')
        if i in hard:frozen[i]=(a,r)
        jobs[kind].append(i);known[i]=t
    joint=(here/'joint.txt').read_text().splitlines()
    triple(joint,frozen);controls(joint,frozen)
    if sys.argv[1:]==['audit']:
        print('accepted',len(src),'records with method totals',{k:len(v)for k,v in jobs.items()})
        return
    for kind,lim in [('search',5000000),('dense',26000000),('adaptive',60000000)]:
        ids=jobs.pop(kind,[])
        if not ids:continue
        dest=b/('verify-'+kind)
        sp.run(['nice','-n','19',os.getenv("CXX","c++"),'-std=c++20','-O3','-Wall','-Wextra','-Werror',kind+'.cpp','-o',dest],check=True,cwd=here)
        for off in range(0,len(ids),32):
            batch=ids[off:off+32]
            r=sp.run(['nice','-n','19',str(dest),str(lim)],text=True,input=''.join(data[i]+'\n'for i in batch),stdout=sp.PIPE,check=True)
            for i,q in zip(batch,r.stdout.splitlines(),strict=True):assert core(q)==known[i],i
        print('verified',kind,len(ids),flush=True)
    assert jobs.pop('triple')==list(hard)
    dest=b/'verify-triple'
    sp.run(['nice','-n','19',os.getenv("CXX","c++"),'-std=c++20','-O3','-Wall','-Wextra','-Werror','triple.cpp','-o',dest],check=True,cwd=here)
    result=sp.run(['nice','-n','19',str(dest),'60000000'],text=True,input=''.join(data[i]+'\n'for i in hard),stdout=sp.PIPE,check=True)
    assert [core(s) for s in result.stdout.splitlines()]==joint
    assert not jobs
    print('All 7159 individual tables verified')
if __name__=='__main__':
    if sys.argv[1:] in (['replay'],['audit']):replay()
    else:assemble(sys.argv[1:]==['seal'])
