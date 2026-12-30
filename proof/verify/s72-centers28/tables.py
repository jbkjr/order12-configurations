from itertools import product, combinations
from collections import Counter, defaultdict
V=[x for x in product(range(3),repeat=4) if any(x) and next(y for y in x if y)==1]
def dot(x,y):return sum(a*b for a,b in zip(x,y))%3
H=[sum(1<<i for i,y in enumerate(V)if not dot(x,y))for x in V]
L=sorted(set(x&y for x,y in combinations(H,2)))
assert len(L)==130 and len(H)==40
def bits(x):return [i for i in range(40)if x>>i&1]

from pathlib import Path
from collections import Counter
if not __debug__:raise RuntimeError
W=(1<<40)-1
def maps(X,l,sheets):
 seen=W^X
 A,B=bits(l&seen)
 x,y=bits(l&X)
 T=seen|l
 grids=[h&~l for h in sheets]
 assert len(grids)==2
 d=[q&T for q in L]
 # Each line trace through exactly one missing direction chooses one of two centers.
 # Traces with no affine position are singletons and are fixed by degrees.
 use=[i for i,q in enumerate(L) if q!=l and q&l&X and d[i]&~l]
 assert len(use)<=24
 flip={}
 n=0
 for i in use:
  if i in flip:continue
  todo=[i];flip[i]=n;n+=1
  while todo:
   v=todo.pop()
   for j in use:
    if j not in flip and d[j]&d[v]&seen:
     todo.append(j);flip[j]=flip[v]
 for p in bits(seen&~l):
  a,b=[i for i in use if d[i]>>p&1]
  assert flip[a]==flip[b] and (d[a]|d[b])&l&X==l&X
 J=[]
 for z in range(0,1<<n,2):
    t=d.copy()
    for i in use:
      if z>>flip[i]&1:t[i]^=l&X
    D=sorted(q for q in t if q.bit_count()>=2)
    # Every visible pair determines exactly one trace.
    assert len(D)==len(set(D)) and max(q.bit_count() for q in D)==4
    if any(sum(q>>r&1 for q in D)>13 for r in (x,y)):continue
    for r in bits(T):
       D1=[q^(1<<r) for q in D if q>>r&1]
       assert len(D1)<=13 and all(sum(q>>p&1 for q in D1)==1 for p in bits(T^(1<<r)))
    assert len(D)+sum(13-sum((q>>r)&1 for q in D)for r in bits(T))==130
    assert len(D)<=128
    data=sorted(sum(1<<a for a,r in enumerate(bits(T))if q>>r&1)for q in D)
    J.append((z,T.bit_count(),len(D),data))
 return J
def main():
 f=Path(__file__).resolve().parent
 keys=[int(s.split()[1])for s in (f.parent/'s72-twoarc/results.txt').read_text().splitlines()if s.startswith('residual ')]
 assert len(keys)==len(set(keys))==10
 tasks=[]
 for X in keys:
   done=0
   for l in L:
    if (l&X).bit_count()!=2:continue
    sheets=[h for h in H if l&~h==0 and not(h&~l&X)]
    if len(sheets)<2:continue
    work=maps(X,l,sheets)
    print(X,l,len(work),Counter((m,n)for z,m,n,data in work))
    for z,m,n,data in work:tasks.append((X,l,z,m,n,data))
    done+=1
   if not done:print('omitted',X)
 with (f/'build/jobs').open('w')as jobs,(f/'build/inputs').open('w')as inputs:
    for i,(X,l,z,m,n,data) in enumerate(tasks):
      print(i,X,l,z,m,n,file=jobs)
      print(i,m,n,*data,file=inputs)
 assert len(tasks)==144 and len({s[:2] for s in tasks})==14 and len({s[0] for s in tasks})==8
 print(len(tasks),'tasks')
if __name__=='__main__':main()
