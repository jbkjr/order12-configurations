"""Verify the prepared input hashes and the no-pair mask keys before replay."""

from hashlib import sha256
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
source = here.parent / "s72-inner26"
build = Path(sys.argv[1])
assert __debug__
expected = {}
for row in (source / "inputs.sha256").read_text().splitlines():
    digest, name = row.split()
    filename = Path(name).name
    assert filename not in expected
    expected[filename] = digest
assert len(expected) == 14 and "stats" in expected
for filename, digest in expected.items():
    assert sha256((build / filename).read_bytes()).hexdigest() == digest
assert (source / "stats.txt").read_bytes() == (build / "stats").read_bytes()
census = (here.parent / "s72-26/census.txt").read_text().splitlines()
keys = [line.split()[2] for line in census if line.startswith("no pair ")]
stats = [line.split()[0] for line in (source / "stats.txt").read_text().splitlines()]
assert len(keys) == len(set(keys)) == 13 and keys == stats
assert set(expected) == {"stats", *(key + ".in" for key in keys)}
print("All 14 archived SHA-256 pins and 13 no-pair mask keys match.")

assert sha256((here / "stabilizers.txt").read_bytes()).hexdigest() == "d2d123d429e5b2f68f42cd5b3fdd30f89791422001a5e8ecfed75ccb06c612ca"
print("Stabilizer source SHA-256 d2d123d429e5b2f68f42cd5b3fdd30f89791422001a5e8ecfed75ccb06c612ca")
