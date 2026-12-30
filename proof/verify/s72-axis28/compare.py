"""Compare every first cover count and every later removal between solvers."""
import re
from pathlib import Path
from collections import Counter
if not __debug__:raise RuntimeError("assertions required")
v=Path(__file__).resolve().parent
def compare(primary,other):
 assert len(primary)==758 and len(other)==758
 assert other[0]=='exact-cover and paired-root positive and negative controls passed'
 assert other[-1]=='excluded 756'
 totals=Counter()
 for i,(p,q)in enumerate(zip(primary[:-2],other[1:-1],strict=True)):
  mask=113 if i<216 else (1352 if i<432 else (2244 if i<540 else 4674))
  n=127 if mask==2244 else 126
  assert re.fullmatch(r'\d+ \d+ \d+ \d+(?: \d+:\d+)*',p)
  label,rows,root,covers,*rest=p.split()
  assert int(label)==i
  pp=q.split()
  assert re.fullmatch(r'id \d+ partitions \d+ with singleton \d+ four-roots \d+ first \d+ first partitions \d+ first resolutions \d+(?: failed@\d+=\d+)* EXCLUDED',q)
  assert (pp[1],pp[3],pp[10],pp[16])==(label,rows,root,covers)
  seen={int(root)}
  failures=[]
  count=int(covers)
  for piece in rest:
   name,rem=map(int,piece.split(':'))
   assert name not in seen and 0<=name<n and count>0 and 0<=rem<=count
   seen.add(name)
   if rem<count:failures.append(f'failed@{name}={count-rem}')
   count=rem
  assert count==0 and pp[17:-1]==failures
  totals[mask,'cases']+=1
  totals[mask,'empty']+=int(covers)==0
  totals[mask,'covers']+=int(covers)
 assert tuple(sum(v for (x,a),v in totals.items()if a==key)for key in ('cases','empty','covers'))==(756,752,254664)
 return totals
def go():
 p=(v/'build/latest').read_text().splitlines()
 q=(v.parent/'s72-axis28-alt/build/verdicts').read_text().splitlines()
 counts=compare(p,q)
 for x in sorted(set(x for x,a in counts)):
  print(x,*(counts[x,a]for a in ('cases','empty','covers')))
 h=next(i for i in range(756) if int(p[i].split()[3])>0)
 altered=q.copy()
 altered[h+1]=re.sub(r'failed@(\d+)=\d+',r'failed@\1=999999',q[h+1],count=1)
 for a,b in [(p[:-1],q),([p[1],*p[1:]],q),([p[0]+' OPEN',*p[1:]],q),(p,altered)]:
  try:compare(a,b)
  except AssertionError:continue
  raise AssertionError('corruption accepted')
 print("PASS 756 cases, 752 empty, 254664 first covers, 4 corruption controls")
if __name__=='__main__':go()
