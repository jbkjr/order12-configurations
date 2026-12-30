"""Use the independent row solver on the original 6,659 switched tables."""
from pathlib import Path
from hashlib import sha256
import sys
if not __debug__:raise RuntimeError("enable assertions")
src=Path(__file__).resolve().parents[1]/'s72-arc26'
def checked(p,h):
    b=p.read_bytes()
    assert sha256(b).hexdigest()==h
    return b.decode().splitlines()
records=checked(src/'closed.txt','a94a675c0be788d5c19f11787235cb65c65c73ce06e818237b94d04cfec01959')
decks=checked(src/'build/expanded','82c88b2315f08f7f77ee1feed9dfecd1a1f37df9f9441f31c5dd0316653d90dd')
assert len(decks)==6659 and len(records)==7159
def inputs():
    print(len(decks))
    for j,row in enumerate(decks):
        i,n,b,*tr=row.split()
        m,k,*data=records[j].split()
        assert int(k)==int(i)==j and int(n)==28 and int(b)==len(tr)
        assert data[-1]=='excluded' and m in ('search','dense')
        print(i,n,b,data[data.index('covers')+1],*tr)
def audit(lines):
    lines=iter(lines)
    total=0;empty=0
    for i in range(6659):
       data=records[i].split()
       first=next(lines).split()
       assert first[:2]==['mask',str(i)] and first[2::2]==['named','meeting','menu','first','covers','first_nodes']
       assert first[3:12:2]==[data[3],data[5],data[7],data[9],data[15]]
       num=int(first[11]);total+=num;empty+=not num
       seen={int(first[9])};left=num
       while True:
           s=next(lines).split()
           if s[0]!='anchor':break
           assert int(s[1]) not in seen
           seen.add(int(s[1]))
           a,b=map(int,s[2].split('->'))
           assert left==a and 0<=b<=a
           left=b
       assert s[:10]==['result',str(i),'primary',str(num),'pairwise','0','remaining','0','verdict','excluded']
       assert left==0
    assert next(lines)=='CHECKED 6659' and not list(lines)
    assert (total,empty)==(6441834,5021)
    return total,empty
if __name__=='__main__':
 if sys.argv[1:] == ['inputs']:inputs()
 else:
    rows=Path(sys.argv[1]).read_text().splitlines()
    print('All 6659 switched tables match, covers and empty counts',audit(rows))
    h=next(i for i,s in enumerate(rows)if s.startswith('result '))
    for bad in [rows[:-1],rows[:h]+rows[h+1:],rows[:h]+[rows[h].replace('excluded','open')]+rows[h+1:]]:
        try:audit(bad)
        except (AssertionError,StopIteration,IndexError):continue
        raise AssertionError('corruption not rejected')
    print('Missing footer, dropped result and non-exclusion rejected')
