"""Verify complete terminal records and keep every interrupted index pending."""
from pathlib import Path
import collections,sys,json,hashlib
if not __debug__:raise RuntimeError('assertions required')
b=Path(__file__).resolve().parent/'build'
def check(raw):
    words=raw.partition(" cpu ")[0].split()
    key=int(words[0])
    if words[1:]==['timeout']:return key,None,'timeout'
    assert words[1:15:2]==['names','total','rows','root','size','nodes','covers']
    assert words[-6::2]==['tests','kept_limits','result']
    names,total,rows,root,size,nodes,covers=map(int,words[2:15:2])
    assert 0<names<=min(128,total) and total<=130 and 0<=size<=rows
    assert 0<=root<names and nodes>0 and covers>=0
    state=words[-1]
    assert state in ('excluded','limit','pending')
    prev=covers;seen={root}
    for step in words[15:-6]:
        x,n=map(int,step.split(':'))
        assert 0<=x<names and x not in seen and prev>0 and 0<=n<=prev
        seen.add(x)
        prev=n
    assert int(words[-5])>=0 and int(words[-3])>=0
    if state=='limit':assert len(seen)==1
    if state=='pending':assert prev>0
    if state=='excluded':assert prev==0
    if int(words[-3])>0 and state=='excluded':state='secondary limit'
    return key,(covers,root,rows,prev),state
def summary(label,required,lines):
    hist=collections.Counter()
    total=0;zero=0;open_ids=[]
    for i in required:
        if i not in lines:hist['untried']+=1;continue
        data,state=lines[i]
        hist[state]+=1
        if state=='excluded':total+=data[0];zero+=int(data[0]==0)
        else:open_ids.append(i)
    print(label,dict(hist),'complete first covers',total,'empty',zero,'residual',open_ids[:20])
    return len(open_ids)+hist['untried']
def audit(final):
    pair=range(6659)
    listed=[int(s.split()[0])for s in (b/'base.in').read_text().splitlines()]
    assert len(listed)==len(set(listed))==500
    r={};retry=[]
    for index,row in enumerate((b/'pairs.log').read_text().splitlines()):
        k,data,state=check(row)
        assert k==index and k not in r
        r[k]=(data,state)
        if state!='excluded':retry.append(k)
    assert len(r)==6659 and len(retry)==7
    q=(b/'long/results').read_text()
    if not q.endswith('\n'):
        assert not final
        q=q.rpartition('\n')[0]
    for k,row in zip(retry+listed,q.splitlines()):
        i,data,state=check(row)
        assert k==i
        if i in retry:
            assert r[i][1]=='pending' and data[:3]==r[i][0][:3]
        else:assert i not in r
        r[i]=(data,state)
    assert len(q.splitlines())<=507
    a=summary("paired",pair,r)
    s=summary("single",listed,r)
    if final:assert a==s==0 and len(q.splitlines())==507
if __name__=='__main__':
 audit(sys.argv[1:]==['full'])
