"""Negative controls for transcript completeness and cap handling."""
from audit import here, verdict, read
from tempfile import TemporaryDirectory
from pathlib import Path
from hashlib import sha256
if not __debug__: raise RuntimeError("assertions required")
def reject(f):
    try:f()
    except (ValueError,AssertionError):return
    raise AssertionError("accepted mutation")
raw=(here/'last159.txt').read_text()
sig=(here/'final11.txt').read_text().splitlines()[10].split()
assert sig[0]=='8599646039' and sig[5]==sha256(raw.encode()).hexdigest()
assert verdict("0 30 1 13 3:7 12:0")==(0,13)
assert verdict("0 30 OPEN")==verdict("0 30 1 13 3:1 SURVIVES OPEN")==(0,None)
def closed(t):
    assert verdict(t)[1] is not None
for line in ["0 30 1 13 3:7","0 30 1 13 3:14 5:0","0 30 1 13 1:0","0 30 1 12 2:0 OPEN"]:
    reject(lambda:closed(line))
with TemporaryDirectory() as tmp:
    p=Path(tmp)/"test"
    q=raw.splitlines()
    p.write_text(raw)
    assert len(list(read(p,0,159)))==159
    for lines in [q[:-1],q[:4]+q[3:4]+q[5:],list(reversed(q))]:
        p.write_text('\n'.join(lines)+'\n')
        reject(lambda:list(read(p,0,159)))
print('Transcript controls passed, OPEN retained, seven mutations rejected')
