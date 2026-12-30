"""Join an independent count for every final-mask row to the sealed records."""
from pathlib import Path
import re,sys
from hashlib import sha256
base=Path(__file__).resolve().parent
if not __debug__:raise RuntimeError('enable assertions')
mask=26048868699
def read(source):
 cells={}
 for line in source.splitlines():
    if not line.startswith(str(mask)+' ') or not re.search(r' (COUNTED|EXCLUDED) nodes ',line):continue
    fields=line.split()
    ident,anchor,count=map(int,[fields[2],fields[fields.index('first')+1],fields[fields.index('resolutions')+1]])
    assert ident not in cells or cells[ident]==(anchor,count)
    cells[ident]=(anchor,count)
 return cells
def check(cells):
 assert set(cells)==set(range(5247))
 p=base.parent/'s72-joint26/26048868699.records'
 assert sha256(p.read_bytes()).hexdigest()=='9286152f7bbedaecd85bad636d52f88af9bac272f28f7b06aeabde8818647a7a'
 for i,row in enumerate(p.read_text().splitlines()):
    fields=row.split()
    assert int(fields[0])==i and cells[i]==tuple(map(int,fields[4:6]))
 assert sum(c for k,c in cells.values())==155517869
 assert cells[5130]==(70,238336)
if __name__=='__main__':
 cells=read((Path(sys.argv[1]) if len(sys.argv)>1 else base/'primary.txt').read_text())
 check(cells)
 for t in ({k:v for k,v in cells.items()if k!=21},{**cells,5130:(70,238335)},{**cells,5130:(71,238336)}):
    try:check(t)
    except AssertionError:continue
    raise AssertionError("bad count accepted")
 print('All 5247 first domains agree on the exact same roots, 155517869 covers. Three corruptions rejected.')
