from twentynine import *
from functools import cache
def run(X,x):
 a=1<<x; S=2**40-1-X
 F=[q&S for q in L if q&a]
 C=[q&S for q in L if not q&a]
 # If empty traces occur, they need to be allocated to the x pencil.
 assert all(C)
 tr=[t for t in F if t.bit_count()==3]
 tw=[t for t in F if t.bit_count()==2]
 si=[t for t in F if t.bit_count()==1]
 assert len(tr)==4
 @cache
 def covers(T,n):
    if not n:return [()] if not T else []
    if T.bit_count()<n or T.bit_count()>4*n:return []
    p=T&-T
    return [(i,*z)for i,t in enumerate(C)if (t&p) and t&T==t for z in covers(T^t,n-1)]
 res=Counter()
 for g in tr:
  line=[t for t in tr if t!=g]
  for flag in product(range(4),repeat=len(si)): # high P=0 or Q1..3
    if flag.count(0)+3+len(tw)>10:continue
    D=[sum(t for i,t in enumerate(si) if flag[i]==p)for p in range(4)]
    G=[covers(g|(sum(si)^D[0]),3)]
    if not G[0]:continue
    for j in range(1,4):G.append(covers(S^(g|line[j-1]|D[j]),6))
    if not all(G):continue
    res['possible']+=1
    for A in product(*G):
      if len(set().union(*A))!=21:continue
      res['placements']+=1
      res[test(A,g,line,tw,si,flag,S,C,covers)]+=1
 return res

def test(A,g,line,tw,si,flag,S,C,covers):
 def menu(root):
  if root==0:
    anchor=g
    reject=set().union(*A[1:])
    slots=7
    D=sum(x for x,k in zip(si,flag)if k==0)
    possible=[(t,)for t in tw+([D] if len(tw)==6 else [])]
  else:
    anchor=line[root-1]
    reject=set(A[0])|set(A[root])
    slots=8
    possible=list(product(*([[0]+[v for v,k in zip(si,flag)if k==j]for j in range(1,4)if j!=root])))
  required={i for i,z in enumerate(C)if not z&anchor and i not in reject}
  assert len(required)==9*slots
  charged={y for t in possible for y in t if y}
  named={y:i+117 for i,y in enumerate(sorted(charged))}
  universe=sum(1<<i for i in required)+sum(1<<i for i in named.values())
  rows=[]
  for extra in possible:
    z=sum(1<<named[y]for y in extra if y)
    for b in covers(S^anchor^sum(extra),9):
      if not reject.isdisjoint(b):continue
      v=z+sum(1<<i for i in b)
      assert v&universe==v
      rows.append(v)
  cols=[0]*128
  for i,r in enumerate(rows):
    while r:
      v=r&-r;r-=v
      cols[v.bit_length()-1]|=1<<i
  bad=[]
  for r in rows:
    u=0
    while r:
      v=r&-r;r-=v;u|=cols[v.bit_length()-1]
    bad.append(u)
  return universe,rows,cols,bad
 def gen(data,left,allowed,picked):
    _,rows,cols,bad=data
    if not left:
       yield picked;return
    s=left;best=10**7
    while s:
       v=s&-s;s-=v;ids=allowed&cols[v.bit_length()-1];n=ids.bit_count()
       if n==0:return
       if n<best:best=n;choice=ids
    while choice:
       z=choice&-choice;choice-=z;i=z.bit_length()-1
       yield from gen(data,left^rows[i],allowed&~bad[i],picked+[rows[i]&((1<<117)-1)])
 base=menu(0)
 starts=list(gen(base,base[0],(1<<len(base[1]))-1,[]))
 if not starts:return 'none'
 for j in range(1,4):
    data=menu(j);bad={}
    def possible(r):
       t=(1<<len(data[1]))-1
       for x in r:
         if x not in bad:
           once=twice=0;m=x
           while m:
             b=m&-m;m-=b;v=data[2][b.bit_length()-1]
             twice|=once&v;once|=v
           bad[x]=twice
         t&=~bad[x]
       return bool(next(gen(data,data[0],t,[]),None))
    starts=[r for r in starts if possible(r)]
    if not starts:return 'secondary'+str(j)
 return 'open'
if __name__=='__main__':
 stats=Counter()
 for t in open('build/positive'):
  g,X,x,*counts=t.split()
  if counts[-1]!='4' or g!='solo':continue
  r=run(int(X),int(x));stats.update(r)
  if r['placements']:print(X,r,flush=True)
 print(stats)
