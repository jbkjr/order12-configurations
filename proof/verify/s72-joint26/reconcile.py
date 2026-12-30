"""Reconcile finished deck tests, never count a partial result or timeout."""
import hashlib
import json
import re
import os
from collections import Counter
from pathlib import Path
import sys

if not __debug__: raise RuntimeError("enable assertions")
HERE=Path(__file__).resolve().parent
V=HERE.parent
MID=137482218327
LAST=26048868699
COUNT={MID:5403,LAST:5247}
DIGEST={
    MID:'ad72f6063df34d3aace7029824fe8183a3fdd15dcf520847d4835b2c0e87a06a',
    LAST:'d8ccec88d7be6867e3eeed9525772d13cc3f7d461a30079e3b72307d0886f971'}
DENSE='388bf401e8d912abead81002c73fc81c562985dd1507a96cfb1ff70ef0cf917b'
SLOW='e6a8ff1f1b21ef12837e97480e375fe594dd3af94f3646e646bdaafa03f50297'
RES='d9695adb33fcd3e47ee0773b776634d87b8a793a8b2bd274c4860e6264abfafa'
def sha(file):return hashlib.sha256(file.read_bytes()).hexdigest()

def check_inputs(where):
    assert sha(V/'s72-inner26/solve.cpp')==SLOW
    assert sha(V/'s72-fast26/dense.cpp')==DENSE
    for x in COUNT:
        file=where/f'{x}.in'
        assert sha(file)==DIGEST[x]
        a=file.read_text().splitlines()
        assert len(a[0].split())==130
        assert len([l for l in a[1:]if l.startswith('13 ')])==COUNT[x]

def record(i,kind,cap,r,root,n,seq):
    assert i>=0 and 0<=root<128 and 0<=n<=2000000
    keys={root}
    k=n
    for j,b in seq:
        assert k>0 and 0<=b<=k and 0<=j<128 and j not in keys
        k=b
        keys.add(j)
    assert k==0
    return ' '.join(map(str,[i,kind,cap,r,root,n,*[f'{j}:{b}'for j,b in seq]]))

def retained(line):
    cap,tries,i,t,root,n,*fields=line.split()
    assert (int(cap),int(tries)) in [(400000,1),(1000000,4),(4000000,12),(12000000,36),(5000000,6),(25000000,20)]
    assert int(t)>0
    seq=[tuple(map(int,x.split(':')))for x in fields]
    return record(int(i),'classic',int(cap),int(tries),int(root),int(n),seq)

def wide(line,want,limit):
    parts=line.split()
    assert parts[-1].startswith('total_cpu=') or parts[-1]=='verdict=limit'
    kv=[v.split('=',1)for v in parts]
    assert all(len(v)==2 for v in kv)
    c=Counter(k for k,v in kv)
    for key in ('witness','cap','mode','root','primary_nodes','primary_solutions','primary_limit','verdict'):
        assert c[key]==1
    f=dict(kv)
    assert int(f['witness'])==want and int(f['cap'])==limit and f['mode']=='wide'
    n=int(f['primary_solutions'])
    nodes=int(f['primary_nodes'])
    assert 0<nodes<=limit+1 and 0<=n<=2000000
    if f['verdict']=='limit':
        assert (f['primary_limit']=='nodes' and nodes==limit+1) or (f['primary_limit']=='solutions' and n==2000000)
        return None
    assert nodes<=limit and f['primary_limit']=='none' and f['verdict'] in ('excluded','open')
    assert c['secondary_limits']==c['retained']==1
    assert c['limits']==c['nodes']==c['secondary']
    assert int(f['secondary_limits'])==sum(int(v)for k,v in kv if k=='limits')
    if int(f['secondary_limits'])>0:return None # stricter than needed
    assert int(f['secondary_limits'])==0
    b=n
    seq=[]
    for k,v in kv:
        if k=='secondary':
            a=re.fullmatch(r'(\d+):(\d+)->(\d+)',v)
            assert a
            name,before,after=map(int,a.groups())
            assert b==before and 0<=after<=before
            seq.append((name,after))
            b=after
    assert b==int(f['retained']) and (b==0)==(f['verdict']=='excluded')
    if b:return None
    return record(want,'wide',limit,1,int(f['root']),n,seq)

def summary(mask,rows):
    counts=Counter()
    for i,l in rows.items():
        label,method,cap,trials,r,n,*tail=l.split()
        assert i==int(label) and 0<=i<COUNT[mask]
        assert method in ('wide','classic')
        assert l==record(i,method,int(cap),int(trials),int(r),int(n),
                          [tuple(map(int,s.split(':')))for s in tail])
        counts[method]+=1
        counts['first']+=int(n)
        counts['empty']+=int(n)==0
    return dict(sorted(counts.items()))

def full(mask,rows):
    assert set(rows)==set(range(COUNT[mask]))
    print(mask,summary(mask,rows))
    return ''.join(rows[j]+'\n' for j in range(COUNT[mask]))

def reject(f):
    try:f()
    except (ValueError,AssertionError):return
    raise AssertionError('bad transcript accepted')

def controls():
    example='witness=2 cap=92 mode=wide root=80 primary_nodes=91 primary_solutions=2 primary_limit=none secondary=20:2->1 nodes=17 limits=0 secondary=19:1->0 nodes=2 limits=0 secondary_limits=0 retained=0 verdict=excluded total_cpu=1'
    assert wide(example,2,92)=='2 wide 92 1 80 2 20:1 19:0'
    for f,t in [('witness=2','witness=3'),('cap=92','cap=90'),('19:1->0','20:1->0'),('20:2','20:3'),('19:1->0','19:1->1'),('none','nodes'),('retained=0','retained=2'),('secondary_limits=0','secondary_limits=1')]:
        reject(lambda:wide(example.replace(f,t),2,92))
    assert wide('witness=0 cap=5 mode=wide root=32 primary_nodes=6 primary_solutions=0 primary_limit=nodes verdict=limit',0,5) is None
    reject(lambda:retained('400000 1 1 15000 23 1 53:1'))
    reject(lambda:full(LAST,{i:'' for i in range(COUNT[LAST]-1)}))
    print('controls: 10 corruptions rejected, cap not counted')

