from twentynine import *
from simultaneous import encode
S=2**40-1
with open('build/base.in','w')as f:
 for line in open('build/census'):
    if not line.startswith('no pair '):continue
    X=int(line.split()[2]);t=[z for z in encode(S^X,L)if z.bit_count()>1]
    print(X,26,len(t),*t,file=f)
