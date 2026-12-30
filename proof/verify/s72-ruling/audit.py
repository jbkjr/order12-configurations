"""Check the transcript and reject incomplete and corrupted outcomes."""
import sys
from pathlib import Path
if not __debug__:raise RuntimeError
def check(x):
 assert len(x)==7 and x[-1]=='EXCLUDED'
 label,source,key,num,cost,nodes=x[0].split()
 assert (label,source,key,cost)==('first','72','resolutions','nodes')
 assert int(nodes)>0
 n=int(num)
 assert n==1359357
 for a,s in zip([40,42,43,44,5],x[1:-1],strict=True):
    c=s.split()
    assert c[::2]==['next','slots','candidates','before','after','nodes']
    i,slots,m,before,after,nodes=map(int,c[1::2])
    assert i==a and slots==(10 if a==5 else 9)
    assert m>0 and nodes>0 and n==before and 0<=after<=before
    n=after
    if a==44:assert after==19
 assert n==0
p=Path(sys.argv[1]).read_text().splitlines()
check(p)
for q in (p[:-1],p[:2]+p[3:],p[:2]+[p[1]]+p[3:],p[:-2]+[p[-2].replace('after 0','after 1')]+p[-1:]):
 try:check(q)
 except AssertionError:continue
 raise AssertionError("accepted invalid claim")
print('No footer, missing or duplicate anchor, nonzero survivor mutations rejected')
