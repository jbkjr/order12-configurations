"""Join the pinned base deck inputs with completed primary comparison counts."""

from pathlib import Path
import re

base = Path("build")
lines = (base / "base.in").read_text().splitlines()
assert len(lines) == 500
decks = {}
for line in lines:
    x, n, b, *blocks = line.split()
    assert x not in decks and int(n) == 26 and int(b) == len(blocks)
    decks[x] = n, b, blocks
counts = {}
for line in (base / "primary-reference.txt").read_text().splitlines():
    m = re.match(r"([0-9]+).*? covers ([0-9]+)(?: |$)", line)
    if m:
        x, c = m.groups()
        if x in decks and " result limit" not in line:
            counts[x] = int(c)
assert set(counts) == set(decks), sorted(set(decks) - set(counts))
early = ["4311759359", "59391", "4311759807"]
order = early + [x for x in decks if x not in early]
with (base / "cases.in").open("w") as out:
    print(len(order), file=out)
    for x in order:
        n, b, masks = decks[x]
        print(x, n, b, counts[x], *masks, file=out)
