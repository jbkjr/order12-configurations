"""Direct, separate construction of 130 lines for the exceptional zero-sum mask."""
from itertools import product, combinations

X=209871159
points=[p for p in product(range(3),repeat=4) if any(p) and next(t for t in p if t)==1]
def position(x):
    a=next(t for t in x if t)
    return points.index(tuple(a*t%3 for t in x))

def along(i,j,c):
    return position(tuple((a+c*b)%3 for a,b in zip(points[i],points[j])))

if not __debug__:
    raise RuntimeError('assertions required')
lines={sum(1<<z for z in {i,j,along(i,j,1),along(i,j,2)}) for i,j in combinations(range(40),2)}
assert len(lines)==130 and all(l.bit_count()==4 for l in lines)
assert all(sum(1 for l in lines if l>>i&1 and l>>j&1)==1 for i,j in combinations(range(40),2))
visible=[i for i in range(40)if not X>>i&1]
deleted=[i for i in range(40)if X>>i&1]
assert len(visible)==28 and len(deleted)==12
def mask(l,I):
    return sum(1<<i for i,p in enumerate(I)if l>>p&1)
for l in sorted(lines):
    print(mask(l,visible),mask(l,deleted))
