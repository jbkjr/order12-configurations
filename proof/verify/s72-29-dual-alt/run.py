"""Feed strict, exact JSON price tables into the independent C++ verifier."""

import hashlib
import json
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent
SOURCE = HERE.parents[1] / "attack/s72-lead/puncture/prices"
CASES = (
    (4311756567, 11, "d0-base.json"),
    (4311754047, 11, "d1-base.json"),
    (2238839, 11, "price2.json"),
    (4311757215, 11, "price3.json"),
)


def unique(entries):
    result = {}
    for key, value in entries:
        assert key not in result
        result[key] = value
    return result


def steps(raw):
    data = json.loads(raw, object_pairs_hook=unique)
    if set(data) == {"row", "charges"}:
        assert type(data["row"]) is list and type(data["charges"]) is list
        assert all(type(x) is int for row in data["row"] for x in row)
        pairs = [(i, j) for i, j, _ in data["row"]]
        assert len(set(pairs)) == len(pairs)
        indices = {index for _, _, index in data["row"]}
        assert indices == set(range(len(indices)))
        for charge in data["charges"]:
            assert len(charge) == len(indices) and all(type(x) is int for x in charge)
            yield {(i, j): charge[index] for i, j, index in data["row"]}
    else:
        prices = {}
        for key, price in data.items():
            first, second = map(int, key.split(","))
            assert key == f"{first},{second}" and type(price) is int
            prices[first, second] = price
        yield prices


def main():
    if not __debug__:
        raise RuntimeError("assertions required")
    input_lines = [str(len(CASES))]
    for deleted, limit, filename in CASES:
        raw = (SOURCE / filename).read_bytes()
        print(filename, hashlib.sha256(raw).hexdigest(), flush=True)
        sequence = list(steps(raw))
        input_lines.append(f"{deleted} {limit} {len(sequence)}")
        for prices in sequence:
            input_lines.append(str(len(prices)))
            input_lines.extend(f"{i} {j} {value}" for (i, j), value in prices.items())
    subprocess.run([HERE / "build/check"], input="\n".join(input_lines) + "\n",
                   text=True, check=True)


if __name__ == "__main__":
    main()
