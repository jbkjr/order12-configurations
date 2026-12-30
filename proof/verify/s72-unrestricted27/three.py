from twentynine import *
from functools import cache
def run(X,x):
 A=1<<x
 D=dict(zip(bits(X),null(X)))
 assert X.bit_count()==13 and D[x]==tuple(sum(t)%3 for t in zip(*D.values()))
 assert X in map(int,open("residual.txt").read().splitlines()[-1].split()[2:])
 F=[q&~X for q in L if q&A]
 C=[q&~X for q in L if not q&A]
 assert len(C)==117 and all(C)
 S=2**40-1-X
 tr=[q for q in F if q.bit_count()==3]
 db=[q for q in F if q.bit_count()==2]
 assert len(tr)==3 and len(db)==9
 @cache
 def cover(left,n):
   if not n:return [()]if not left else []
   if left.bit_count()<n or left.bit_count()>4*n:return []
   p=left&-left
   return [(j,)+w for j,v in enumerate(C)if v&p and v&left==v for w in cover(left^v,n-1)]
 print(X,'c sizes',Counter(q.bit_count()for q in C))
 stats=Counter()
 # choose 2 or 3 pairs. Assign by the opposite index.
 from itertools import permutations
 for picks in permutations(db+[0],3):
    b=3-picks.count(0)
    P=cover(sum(picks),3)
    stats['choice'+str(b)]+=1
    if not P:continue
    stats['point'+str(b)]+=1
    Q=[cover(S^tr[i]^sum(picks)^picks[i],6) for i in range(3)]
    if not all(Q):continue
    stats['all'+str(b)]+=1
 assert stats==dict(choice3=504,choice2=216,point2=54,point3=18)
 print(stats, flush=True)
if __name__=='__main__':
 for X,x in [(343882738459,4),(209871167,3)]:run(X,x)
