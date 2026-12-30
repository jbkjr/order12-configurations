"""Independent check of the last two three-triple tangencies."""
from itertools import combinations, permutations, product
from functools import cache
from collections import Counter
if not __debug__:raise RuntimeError("enable assertions")
V=[v for v in product(range(3),repeat=4) if next((a for a in v if a),0)==1]
def normalize(v):return tuple((i*next(a for a in v if a))%3 for i in v)
def span(A,B):
 return frozenset(V.index(normalize([(a*x+b*y)%3 for a,b in zip(A,B)]))for x,y in ((1,0),(0,1),(1,1),(1,-1)))
L={span(a,b)for a,b in combinations(V,2)}
assert len(L)==130
for key,x in [(209871167,3),(343882738459,4)]:
 X={i for i in range(40)if key>>i&1}
 assert x in X and len(X)==13
 # Directly find the quadratic with values 0 at x and 1 at the other deletions.
 def evaluation(v):return tuple(a*b%3 for i,a in enumerate(v)for b in v[i:])
 trial=[evaluation(V[i])for i in sorted(X-{x})+[x]]
 q=next(c for c in product(range(3),repeat=10)if all(sum(a*b for a,b in zip(c,v))%3==(j!=12)for j,v in enumerate(trial)))
 F=[l-X for l in L if x in l]; C=[l-X for l in L if x not in l]
 assert len(C)==117 and all(C) and Counter(map(len,F))=={3:3,2:9,0:1}
 tri=sorted([f for f in F if len(f)==3],key=sorted)
 side=[f for f in F if len(f)==2]
 @cache
 def possible(S,k):
    if not k:return not S
    if not k<=len(S)<=4*k:return False
    i=max(S)
    return any(possible(S-t,k-1)for t in C if i in t and t<=S)
 for j in (2,3):
    ways=passed=0
    for sides in combinations(side,j):
      union=frozenset().union(*sides)
      if not possible(union,3):continue
      for a,b,c in permutations(list(sides)+[frozenset()]*(3-j)):
        ways+=1
        if all(possible(frozenset(range(40))-X-triple-u-v,6) for triple,u,v in zip(tri,[a,b,c],[b,c,a])):passed+=1
    assert (ways,passed)==(54 if j==2 else 18,0)
    print(key,'quadratic',q,'sides',j,'ten',ways,'all',passed)
