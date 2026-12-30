from twentynine import *
from collections import Counter
histo=Counter()
for s in open('build/count'):
 if not s.startswith('solo'):continue
 label,X,k,ch,q,e=s.split();X=int(X)
 if ch=='one' and q=='1' or X==8191:continue
 S=2**40-1-X
 grids=Counter()
 for l in L:
    layers=sorted((S&t&~l).bit_count()for t in H if l&t==l)
    if layers[-2]==9:grids[(l&S).bit_count()]+=1
 histo[ch,tuple(sorted(grids))]+=1
 print(X,ch,e,q,*sorted(grids.items()))
print(histo)
