from twentynine import *
C=Counter();D=Counter();R=Counter();U=Counter()
for t in open('build/upto13.txt'):
 n,X=map(int,t.split())
 if n!=13:continue
 if any(not X&h for h in H):C['complete']+=1;continue
 I=bits(X);g=dict(zip(I,null(X)))
 if not all(map(any,g.values())):C['zero']+=1;continue
 if any(list(g.values()).count(negate(x))>=2 for x in g.values()):C['repeat']+=1;continue
 p=[(i,j)for i,j in combinations(I,2)if g[i]==negate(g[j])]
 k=len(g[I[0]])-3
 s=tuple(sum(v)%3 for v in zip(*g.values()))
 ch='zero' if not any(s) else ('one' if s in g.values()else 'two' if any(all((a+b)%3==c for a,b,c in zip(g[x],g[y],s))for x,y in combinations(I,2))else 'more')
 cat='pair' if p else 'solo'
 C[cat]+=1
 D[cat,k,min(len(p),3)]+=1;R[cat,ch]+=1
 U[cat,min((h&X).bit_count()for h in H)]+=1
 if not p:print('solo',X,k,ch,min((h&X).bit_count()for h in H),sum(l&X==l for l in L))
print(C,D,R,U,sep='\n')
