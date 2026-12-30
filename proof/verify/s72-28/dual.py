"""Check the dual maximal arc criterion on the residual deletion masks."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"attack/s72-lead/puncture"))
from twentynine import null, L
assert __debug__
a=[int(s.split()[1]) for s in Path(sys.argv[1]).read_text().splitlines() if s.startswith("residual ")]
assert len(set(a))==len(a)==13
r=sorted(x for x in a if all(sum(w)%3==0 for w in zip(*null(x))))
assert r==[209871159,413282587,8598335319]
for x in r:
    print(x,*[sum((l&~x).bit_count()==j for l in L) for j in range(5)])
