"""Check the two elementary exclusions with finite projective coordinates."""
from itertools import combinations,product
from pathlib import Path
from collections import Counter

if not __debug__:raise RuntimeError("assertions required")
F=Path(__file__).resolve().parent
U=set(range(40))
V=[p for p in product(range(3),repeat=4) if any(p) and next(a for a in p if a)==1]
planes=[{i for i,p in enumerate(V) if sum(a*b for a,b in zip(p,h))%3==0} for h in V]
lines=set(frozenset(h&k) for h,k in combinations(planes,2))
assert len(lines)==130 and all(len(l)==4 for l in lines)
def unmask(m):return {p for p in U if m>>p&1}
def join(x,y):
 assert x!=y
 s,=[l for l in lines if x in l and y in l]
 return s

def check(X,m,w):
 S=U-unmask(X);l=unmask(m)
 assert l in lines and len(l&S)==2
 a,b=[h-l for h in planes if l<=h and h-l<=S]
 assert len(a)==len(b)==9 and not a&b
 E=S-a-b-l
 assert len(E)==8 and len(set(w))==len(w) and set(w)<=E
 if len(w)==3:
  p,q,r=w
  directions=[join(p,x)&l for x in (q,r)]
  assert all(len(t)==1 for t in directions)
  assert set.union(*map(set,directions))==l-S
  for x in (q,r,*sorted(l&S)):assert not join(p,x)&(a|b)
 else:
  assert len(w)==4
  for x,y in combinations(w,2):
   u=join(x,y)
   assert not u&(a|b) and len(u&set(w))==2
 return True

def negative(X,l,w):
 try:check(X,l,w)
 except (AssertionError,ValueError):return
 raise AssertionError("invalid witness survived")

def run():
 cases={int(s.split()[1])for s in (F.parent/'s72-twoarc/results.txt').read_text().splitlines() if s.startswith('residual ')}
 assert len(cases)==10
 bases=sorted({tuple(map(int,s.split()[1:3]))for s in (F/'build/jobs').read_text().splitlines()})
 assert len(bases)==14
 used=set()
 for X,m in bases:
  if X in used:continue
  used.add(X)
  S=U-unmask(X);l=unmask(m)
  a,b=[h-l for h in planes if l<=h and h-l<=S]
  E=sorted(S-a-b-l)
  good=[]
  for p in E:
   neighbors=[[q for q in E if q!=p and x in join(p,q)]for x in sorted(l-S)]
   if all(neighbors):good.append((p,neighbors[0][0],neighbors[1][0]))
  if not good:good=[w for w in combinations(E,4) if all(not join(i,j)&(a|b) and len(join(i,j)&set(w))==2 for i,j in combinations(w,2))]
  w=good[0]
  assert check(X,m,w)
  negative(X,m,[*w[:-1],w[0]])
  negative(X,m^1,w)
  print(X,m,"star" if len(w)==3 else "clique",*w)
 assert len(used)==8 and used<cases
 assert cases-used=={4311757279,554126303519}
 print("Not treated",*sorted(cases-used))
 print("16 corrupted geometry checks rejected")
if __name__=='__main__':run()
