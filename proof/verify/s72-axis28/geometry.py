from itertools import product, combinations
from collections import Counter
V=[x for x in product(range(3),repeat=4) if any(x) and next(y for y in x if y)==1]
def dot(x,y):return sum(a*b for a,b in zip(x,y))%3
H=[sum(1<<i for i,y in enumerate(V)if not dot(x,y))for x in V]
L=sorted(set(x&y for x,y in combinations(H,2)))
assert len(L)==130 and len(H)==40
def bits(x):return [i for i in range(40)if x>>i&1]

if not __debug__:raise RuntimeError('assertions required')
from pathlib import Path
W=(1<<40)-1
X=4311757279
S=W^X
M=[q&S for q in L]
lines={z for z in M if z}
mult=Counter(M)
assert len([m for m in M if m==0])==3
J={p:[q for q in lines if q>>p&1]for p in bits(S)}
def rec(left,k):
 if not left:yield frozenset()
 elif k>0:
  p=(left&-left).bit_length()-1
  for q in J[p]:
   if not (q&~left):
    for a in rec(left^q,k-1):yield a|{q}

F=[113,1352,2244,4674]
def grids(l):
 assert l in L and (l&S).bit_count()==1
 a,b=[s&~l for s in H if l&~s==0 and not(s&~l&X)]
 assert a.bit_count()==b.bit_count()==9 and not(a&b)
 rest=[s&S&~l for s in H if l&~s==0 and s&~l&X]
 assert sorted(g.bit_count()for g in rest)==[3,6]
 for g in rest:
  for i in bits(g):
   joins=[z for z in L if z>>i&1 and (z&g).bit_count()>1]
   if g.bit_count()==6:assert len(joins)==4
   assert any(not(z&l&S)for z in joins)
 return a,b
def main():
 C=[t&S for t in L if (t&X)==(1<<6)]
 assert len(C)==8 and bits(C[4])==[17,25,36]
 D=C+sorted(t for t in lines if t.bit_count()>1 and t not in C)
 assert len(D)==len(set(D))==120
 assert {i:mult[1<<i]for i in bits(S) if mult[1<<i]}=={5:2,9:2,10:2,11:1}
 D.append(1<<11)
 tests=[{t&S for t in L if (t&g).bit_count()==3}for l in F for g in grids(l)]
 assert all(len(k)==12 for k in tests)
 raw=sel=0
 with open('build/any.in','w') as out, open('build/split.in','w')as f:
  for dest in [out,f]:print(len(D),*D,file=dest)
  c=C[4]
  for a in rec(S^c,12):
    p=a|{c}
    assert sum(p)==S and len(p)<=13
    block=sorted(D.index(x)for x in p if x in D)
    assert len(block)>1 and 4 in block
    print(len(block),*block,file=out)
    raw+=1
    cnt=[len(k&p)for k in tests]
    assert all(cnt[i]==cnt[i^1]for i in range(8))
    if max(cnt)>2:continue
    print(len(block),*block,file=f)
    sel+=1
 assert (raw,sel)==(5045,4799)
 print('anchor',bits(C[4]),'raw',raw,'split',sel,'disjoint names',sum(not(x&c) for x in D))
if __name__=='__main__':main()
