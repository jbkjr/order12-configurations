"""Compare every first cover count and every later removal between solvers."""
import re
from pathlib import Path
from collections import Counter
if not __debug__:raise RuntimeError("assertions required")
v=Path(__file__).resolve().parent
def compare(keys,primary,other):
 assert len(keys)==144 and len(primary)==146 and len(other)==146
 assert other[0]=='exact-cover and paired-root positive and negative controls passed'
 assert other[-1]=='excluded 144'
 totals=Counter()
 for i,(meta,p,q)in enumerate(zip(keys,primary[:-2],other[1:-1],strict=True)):
  idx,mask,base,swap,m,n=map(int,meta.split())
  assert idx==i and m==30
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
 assert tuple(sum(v for (x,a),v in totals.items()if a==key)for key in ('cases','empty','covers'))==(144,84,1636389)
 return totals
def go():
 keys=(v/'build/jobs').read_text().splitlines()
 p=(v/'build/first').read_text().splitlines()
 q=(v.parent/'s72-centers28-alt/build/verdicts').read_text().splitlines()
 counts=compare(keys,p,q)
 for x in sorted(set(x for x,a in counts)):
  print(x,*(counts[x,a]for a in ('cases','empty','covers')))
 assert q[126].split()[13]=='0'
 for a,b in [(p[:-1],q),([p[1],*p[1:]],q),([p[0]+' OPEN',*p[1:]],q),(p,[q[0],q[1].replace('failed@55=61596','failed@55=61595'),*q[2:]])]:
  try:compare(keys,a,b)
  except AssertionError:continue
  raise AssertionError('invalid sample survived')
 print("PASS 144 cases, 84 empty domains, 1636389 first covers, including empty-menu check at 125")
 print("Missing, duplicate, open, altered secondary count rejected")
if __name__=='__main__':go()
