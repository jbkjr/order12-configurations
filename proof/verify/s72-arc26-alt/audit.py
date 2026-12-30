"""Check the saved audit transcript against its pinned 500-case universe."""

from collections import Counter
import gzip
from hashlib import sha256
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
PRIORITY = {4311759359: 2, 59391: 39, 4311759807: 108}


def input_data():
    expected_pins = dict((name, digest) for digest, name in
                         (line.split() for line in (HERE / "inputs.sha256").read_text().splitlines()))
    paths = [("build/base.in", "base.in.gz"), ("build/primary-reference.txt", "primary-reference.txt.gz")]
    opened = {}
    for name, gz in paths:
        data = gzip.decompress((HERE / "fixtures" / gz).read_bytes())
        assert sha256(data).hexdigest() == expected_pins[name]
        opened[name] = data.decode("ascii").splitlines()
    masks = {}
    primary = {}
    for s in opened["build/base.in"]:
        mask, n, b, *blocks = map(int, s.split())
        assert mask not in masks and n == 26 and b == len(blocks)
        masks[mask] = blocks
    for line in opened["build/primary-reference.txt"]:
        m = re.match(r"([0-9]+).*? covers ([0-9]+)(?: |$)", line)
        if m and " result limit" not in line:
            key, count = map(int, m.groups())
            if key in masks:
                primary[key] = count
    assert len(masks) == len(primary) == 500 and masks.keys() == primary.keys()
    return primary


def audit(lines, expected):
    finished = {}
    queue = list(PRIORITY) + [k for k in expected if k not in PRIORITY]
    marked_complete = False
    summary = Counter()
    active = None
    for line in lines:
        if line.startswith("mask "):
            label, x, _, _, _, _, _, _, _, root, _, covers, _, nodes = line.split()
            assert active is None and label == "mask"
            active = int(x)
            assert active == queue[len(finished)]
            assert int(covers) == expected[active] and int(nodes) > 0
            live = int(covers)
            previous = {int(root)}
            residuals = []
        elif line.startswith("  anchor "):
            _, root, flow, _, nodes = line.split()
            a, b = map(int, flow.split("->"))
            assert active is not None and not residuals and 0 <= b <= a == live and a > 0
            assert int(root) not in previous and int(nodes) >= 0
            previous.add(int(root))
            live = b
        elif line.startswith("  residual "):
            values = line.split()
            assert int(values[1]) == len(residuals) and active is not None
            if values[2] == "second":
                assert int(values[5]) > 0 and 0 <= int(values[7]) <= int(values[5])
                assert int(values[9]) >= 0
                residuals.append(int(values[7]) > 0)
                summary["third_limits"] += int(values[9])
            else:
                assert values[2:] == ["no", "completed", "secondary", "domain"]
                residuals.append(True)
        elif line.startswith("result "):
            _, x, _, primary, _, remaining_pair, _, remaining_joint, _, verdict, _, elapsed = line.split()
            x, primary, remaining_pair, remaining_joint = map(int, (x, primary, remaining_pair, remaining_joint))
            assert x == active and x not in finished and primary == expected[x]
            assert remaining_pair == len(residuals) == live and remaining_joint == sum(residuals)
            assert (remaining_joint == 0) == (verdict == "excluded") and verdict in {"excluded", "open"}
            assert float(elapsed) >= 0
            finished[x] = (primary, remaining_pair, remaining_joint)
            summary["primary_covers"] += primary
            summary["pairwise_remaining"] += remaining_pair
            summary["joint_remaining"] += remaining_joint
            summary[verdict] += 1
            active = None
        elif line.startswith("CHECKED "):
            assert not marked_complete and line == "CHECKED 500" and active is None
            marked_complete = True
    assert marked_complete and finished.keys() == expected.keys()
    assert all(finished[x][1:] == (survivors, 0) for x, survivors in PRIORITY.items())
    return finished, summary


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("assertions required")
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else HERE / "replay.txt"
    rows = path.read_text().splitlines()
    expected = input_data()
    results, counts = audit(rows, expected)
    print("Exact census of result records", dict(counts))
    for x in PRIORITY:
        print(x, "primary/pairwise/joint", results[x])
    for edit in (lambda i, line: [], lambda i, line: [line.replace("remaining 0", "remaining 1", 1)]):
        k = next(i for i, line in enumerate(rows) if line.startswith("result "))
        damaged = rows[:k] + edit(k, rows[k]) + rows[k+1:]
        try:
            audit(damaged, expected)
        except AssertionError:
            continue
        raise AssertionError("accepted a corrupted transcript")
    print("Missing and inconsistent terminal record controls rejected.")
