from twentynine import *
def switch(X,i,j):
 assert X.bit_count()==11
 columns=dict(zip(bits(X),null(X)))
 assert any(columns[i]) and columns[i]==negate(columns[j])
 K,T,S=support(X^(1<<i)^(1<<j))
 v=(1<<40)-1-X
 assert S.bit_count()==30 and S>>i&1 and S>>j&1
 g=next(l for l in L if (l>>i&1) and (l>>j&1))
 I=[l for l in L if l!=g and l>>i&1]
 J=[l for l in L if l!=g and l>>j&1]
 assert len(I)==len(J)==12
 possible=[]
 # Build connected components of co-visible intersections.
 sets=[{l}for l in I+J]
 for a in I:
    for b in J:
        if a&b&v:
            u=next(d for d in sets if a in d)
            w=next(d for d in sets if b in d)
            if w!=u:u.update(w);sets.remove(w)
 for flags in product([0,1],repeat=len(sets)-1):
    exch=set().union(*(d for d,t in zip(sets,(0,)+flags) if t))
    if sum(l in I for l in exch)*2!=len(exch):continue
    B=sorted(filter(None,((l^((1<<i)^(1<<j))if l in exch else l)&S for l in L)))
    assert len(B)==len(set(B))==127 and min(m.bit_count()for m in B)==2
    assert all(sum(m>>i&1 and m>>j&1 for m in B)==1 for i,j in combinations(bits(S),2))
    z=tuple(sorted(sum(1<<j for j,t in enumerate(bits(S))if m>>t&1)for m in B))
    possible.append(z)
 return len(sets),possible
tables={}
with open("build/29.log") as census:
    pairs=[tuple(map(int,row.split()[1:4])) for row in census if row.startswith("pair ")]
assert pairs==[(59223,1,8),(8598333271,1,8),(4311753151,7,8),(144847131,23,27)]
for X,i,j in pairs:
    n,T=switch(X,i,j)
    print(X,n,len(T),len(set(T)),Counter(tuple(sorted(Counter(q.bit_count() for q in t).items()))for t in T))
    tables[X]=sorted(set(T))
    assert len(tables[X])==8

with open('build/all.in','w') as f:
    for s in open('build/grid30.txt'): print(s,end='',file=f)
    for a,b,c in [(0,1,2),(0,0,0)]:
        D=0
        for x,y in zip((a,b,c),(1,2,3)):
            pair=sum(1<<V.index(tuple(int(i==j)for i in range(4)))for j in (x,y))
            D|=next(l for l in L if l&pair==pair)
        S=2**40-1-D
        print(8+(b==0),*sorted(sum(1<<i for i,q in enumerate(bits(S))if l>>q&1)for l in L if l&S),file=f)
    for r,deck in enumerate(tables.values()):
        for j,b in enumerate(deck):print(10+r*8+j,*b,file=f)
