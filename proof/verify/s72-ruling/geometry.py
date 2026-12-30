from itertools import product, combinations
from collections import Counter
V=[x for x in product(range(3),repeat=4) if any(x) and next(y for y in x if y)==1]
def dot(x,y):return sum(a*b for a,b in zip(x,y))%3
H=[sum(1<<i for i,y in enumerate(V)if not dot(x,y))for x in V]
L=sorted(set(x&y for x,y in combinations(H,2)))
assert len(L)==130 and len(H)==40
def bits(x):return [i for i in range(40)if x>>i&1]


if not __debug__:raise RuntimeError("assertions required")
X=554126303519
S=(1<<40)-1-X
blank=[i for i,t in enumerate(L)if not t&S]
assert blank==[0,47,121] and sum(L[i]for i in blank)==X
ids=[72]+[i for i in range(130)if i!=72 and i not in blank]
tr=[L[i]&S for i in ids]
assert len(set(tr))==len(tr)==127 and tr[0]==L[72]
assert Counter(t.bit_count()for t in tr)=={1:4,2:36,3:60,4:27}
assert all(sum(t>>x&1 for t in tr)==13 for x in bits(S))
by={i:[j for j,t in enumerate(tr)if t>>i&1]for i in bits(S)}
def rec(rem,slots,a):
 if not rem:yield tuple(sorted(a));return
 if rem.bit_count()>slots*4:return
 v=(rem&-rem).bit_length()-1
 for j in by[v]:
  t=tr[j]
  if t&rem==t:yield from rec(rem^t,slots-1,a+[j])
def generate():
 raw=list(rec(S,13,[]))
 assert len(raw)==len(set(raw))==65040
 orig={tuple(i for i,k in enumerate(ids) if L[k]>>x&1) for x in bits(X)}
 assert len(orig)==12 and orig<=set(raw)
 print('deleted lines',blank,'unrestricted partitions',len(raw),'originals',len(orig))
 for j in [0,40,42,43,44,5]:
    print('anchor',ids[j],'positions',bits(tr[j]),'rows',sum(j in q for q in raw),'disjoint',sum(not tr[j]&t for t in tr))
 with open('build/full.in','w')as f:
    print(len(tr),*tr,file=f)
    for q in sorted(raw):print(len(q),*q,file=f)
if __name__=='__main__':generate()
