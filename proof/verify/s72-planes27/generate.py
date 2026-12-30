from pathlib import Path
from twentynine import *
from simultaneous import encode
keys=[int(x)for x in Path('../s72-unrestricted27/residual.txt').read_text().splitlines()[-1].split()[2:]if int(x) not in (343882738459,209871167)]
assert len(keys)==27
for X in keys:
 v=[x for x in encode(2**40-1-X,L) if x.bit_count()>1]
 print(X,27,len(v),*v)
