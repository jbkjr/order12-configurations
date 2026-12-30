"""Reject incomplete tables and check all terminal counts."""
from pathlib import Path
if not __debug__:raise RuntimeError('enable assertions')
def verify(t):
 assert len(t)==1409
 first=empty=0
 for i,r in enumerate(t):
    z=r.split()
    assert int(z[0])==i and z[-4:]==['kept_limits','0','result','excluded']
    assert z[1:15:2]==['names','total','rows','root','size','nodes','covers']
    n,m,q,a,b,h,k=map(int,z[2:15:2])
    assert 0<n<=128 and n<=m<=130 and 0<=a<n and q>=b>=0 and 0<h<=4000000 and k>=0
    first+=k
    empty+=k==0
    roots={a}
    assert z[-6]=='tests' and int(z[-5])>=0
    for it in z[15:-6]:
      c,y=map(int,it.split(':'))
      assert 0<=c<n and c not in roots and 0<=y<=k and k>0
      k=y;roots.add(c)
    assert k==0
 assert (first,empty)==(2335583,328)
def main():
 t=Path("build/paired-records").read_text().splitlines()
 verify(t)
 i=next(i for i,p in enumerate(t)if ':0 ' in p)
 for u in [t[:-1],[t[1]]+t[1:],t[:i]+[t[i].replace(':0 ',':1 ')]+t[i+1:],[t[0].replace('result excluded','result limit')]+t[1:]]:
    try:verify(u)
    except (AssertionError,ValueError):continue
    raise AssertionError("invalid transcript survived")
 assert Path('build/out27').read_text().splitlines()[-2]=='cases 124 initial_empty 75 resolutions 1513292 maximum 129696 tests 1561946 most_extra 7 open 0'
 print("PASS 1409 switches, 2335583 primary covers, 4 negative controls, 124 grid tables")
main()
