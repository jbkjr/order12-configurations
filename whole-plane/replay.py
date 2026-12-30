"""Offline independent check of 26-point whole-plane cases."""
from __future__ import annotations

import argparse
from hashlib import sha256
from itertools import combinations, product
import lzma
import math
import os
from pathlib import Path
import re
import subprocess
import time

if not __debug__:
    raise RuntimeError("Python assertions must be enabled (do not run with -O)")

HERE = Path(__file__).resolve().parent
BUILD = HERE / "build"

UPSTREAM_PINS = {
    "manifest": "4a9ca7fc6366952bde02f5dc12cb9bd6e39ebe6bb19be9a30cddcb329ab967b5",
    "final11": "cb82ca15e325614ca8fe707e1dadb2fac21b7017197a8797534eac48c6595de5",
    "alt_attempts": "b8a9e85aea26de7129c8716f35ba331625503b2ee511e2adc01fa6d05e2ad293",
    "final_alt_attempts": "a598af3e374b49bb20d9868d4b615fc5364778bac223b184d2015d3e9b8b2fdf",
}

# Canonical order: 11 masks from final11.txt (check_alt.cpp), then 2 final masks (check_final_alt.cpp).
# Tuple: (mask, expected_cases, solver_tag, upstream_in_sha256)
SPECS = (
    (34485592919, 6012, "alt", "83ad33be41b6b71554bd94e3332bf74421391b21c88a799df6dda4a71341bec4"),
    (5414986583, 11345, "alt", "2fead5ea0c8b295fa7c15c016ef3e0bc57ee604318ad2b7997d17415fa9ac3ca"),
    (172118532439, 10807, "alt", "7cdbcbd407e338a650f685d6285fc396989978cad23afaee8f0bf2f3431dce18"),
    (47851287, 22467, "alt", "341936d6cb5dd8557e1e37beea7ee66350d030cc85efdf2c24c9e3cf2a4eca49"),
    (34406802199, 17006, "alt", "d23aff8e0f1987bf5081f85e168ab1aea48cda208880f5abd842008a549277c3"),
    (1120543575, 22312, "alt", "e2ea71f228ef43f4dd8d567561d67029dcf4de771917d53d928a1b33e260650a"),
    (137758794583, 31018, "alt", "d9514e660c26b9db38febba90ea8bdf09d85f07aebdcd4d8e56498d688bb6481"),
    (1120544087, 4650, "alt", "6134dee4ad3c22715cf620640972f9e512892cc8e585846a4bdd02386d04684e"),
    (1254499095, 6103, "alt", "fa9e74c59c6103301aef2792088bd5c134d3c4544aa6d0d9c4d2d50ffa0a7d63"),
    (8884674903, 6544, "alt", "aea37ba724487473de83b3f841468e216bcc59a6124ed1639415efee0939a70c"),
    (8599646039, 159, "alt", "5ba2b724e559bfc130dc59aa1313fdb942c4ca4d7ba092c5a81fea0dec7f6a29"),
    (137482218327, 5403, "final_alt", "ad72f6063df34d3aace7029824fe8183a3fdd15dcf520847d4835b2c0e87a06a"),
    (26048868699, 5247, "final_alt", "d8ccec88d7be6867e3eeed9525772d13cc3f7d461a30079e3b72307d0886f971"),
)
SPEC_BY_MASK = {m: (n, s, h) for m, n, s, h in SPECS}
TOTAL_CASES = sum(n for _, n, _, _ in SPECS)
assert len(SPECS) == 13 and len(SPEC_BY_MASK) == 13 and TOTAL_CASES == 149073

SOLVER_SRC = {"alt": "check_alt.cpp", "final_alt": "check_final_alt.cpp"}
BUNDLE_PINS = {
    "check_alt.cpp": "7f7f637c586915e544b51304fbb52ea17668bae10f3d6424e33ae270aa09b57b",
    "check_final_alt.cpp": "48eb006eb7334d7ca00236857368ea31cab3231f7d0c3f4c931c9d1aff570828",
    "inputs.txt.xz": "d2666f06b37a153adcc5d37f3a327211c8d92b3d32d410181a7a27f578f88aea",
    "records.txt.xz": "c35cc39c1b42dc8b17fd294f30b2e61a02c4843845193f9243179aca47308101",
}

# Representative sample across all 13 masks (38 cases: both solvers, empty domains,
# multi-anchor eliminations up to 4 anchors, and direct 27-point control on all 13 masks).
SAMPLE_CASES = {
    34485592919: (0, 4, 88),
    5414986583: (0, 69),
    172118532439: (0, 1, 16),
    47851287: (0, 56, 57),
    34406802199: (0, 5, 78),
    1120543575: (0, 14, 87),
    137758794583: (0, 42, 131),
    1120544087: (0, 4, 7),
    1254499095: (0, 5, 10),
    8884674903: (0, 9, 17),
    8599646039: (0, 1, 158),
    137482218327: (0, 148, 5402),
    26048868699: (0, 5000, 5246),
}

_U = r"(?:0|[1-9]\d*)"
_CORE = (
    rf"^({_U}) case ({_U}) partitions ({_U}) with singleton ({_U}) four-roots ({_U}) "
    rf"first ({_U}) first partitions ({_U}) first resolutions ({_U})"
    rf"((?: failed@{_U}={_U})*) EXCLUDED nodes ({_U})"
)
DET_RE = re.compile(_CORE + r"$", re.ASCII)
LIVE_RE = re.compile(_CORE + r" cpu (\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)$", re.ASCII)
COUNT_RE = re.compile(
    rf"^({_U}) count ({_U}) partitions ({_U}) with singleton ({_U}) four-roots ({_U}) "
    rf"first ({_U}) first partitions ({_U}) first resolutions ({_U}) "
    rf"COUNTED nodes ({_U}) cpu (\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)$",
    re.ASCII,
)
CONTROLS_BANNER = "exact-cover and paired-root positive and negative controls passed"


def digest_file(path: Path) -> str:
    return sha256(path.read_bytes()).hexdigest()


def check_pin(path: Path, expected: str, label: str) -> bytes:
    raw = path.read_bytes()
    actual = sha256(raw).hexdigest()
    if actual != expected:
        raise ValueError(f"SHA-256 mismatch for {label}: got {actual}, expected {expected}")
    return raw


def verify_bundle_pins() -> None:
    for name, expected in BUNDLE_PINS.items():
        check_pin(HERE / name, expected, name)


def normalized(v: tuple[int, ...]) -> tuple[int, ...]:
    factor = next(x for x in v if x)
    return tuple(factor * x % 3 for x in v)


def build_decks() -> dict[int, dict]:
    """Independently construct PG(3,3) (40 points, 130 sorted line masks, 40 planes) and 13 mask decks."""
    points = [v for v in product(range(3), repeat=4) if any(v) and normalized(v) == v]
    idx = {p: i for i, p in enumerate(points)}
    lines = sorted({
        (1 << idx[a]) | (1 << idx[b])
        | (1 << idx[normalized(tuple((x + y) % 3 for x, y in zip(a, b)))])
        | (1 << idx[normalized(tuple((x - y) % 3 for x, y in zip(a, b)))])
        for a, b in combinations(points, 2)
    })
    planes = sorted({
        sum(1 << i for i, p in enumerate(points) if sum(x * y for x, y in zip(a, p)) % 3 == 0)
        for a in points
    })
    if len(points) != 40 or len(lines) != 130 or len(planes) != 40:
        raise ValueError("Invalid PG(3,3) counts")
    if not all(ln.bit_count() == 4 for ln in lines) or not all(pl.bit_count() == 13 for pl in planes):
        raise ValueError("Invalid PG(3,3) line or plane size")
    pair_hits = [0] * (40 * 40)
    deg = [0] * 40
    for ln in lines:
        pts = [i for i in range(40) if (ln >> i) & 1]
        for p in pts:
            deg[p] += 1
        for i in range(4):
            for j in range(i + 1, 4):
                pair_hits[pts[i] * 40 + pts[j]] += 1
    if any(d != 13 for d in deg) or any(pair_hits[i * 40 + j] != 1 for i in range(40) for j in range(i + 1, 40)):
        raise ValueError("PG(3,3) incidence axioms failed")

    decks = {}
    for mask, _, _, _ in SPECS:
        if not (0 <= mask < (1 << 40)) or mask.bit_count() != 14:
            raise ValueError(f"Mask {mask} is not a 14-point subset of PG(3,3)")
        whole_planes = sum(1 for pl in planes if (pl & mask) == 0)
        if whole_planes < 1:
            raise ValueError(f"Mask {mask} has no whole visible plane")
        visible = [k for k in range(40) if not ((mask >> k) & 1)]
        traces = [sum(1 << i for i, p in enumerate(visible) if (ln >> p) & 1) for ln in lines]
        if any(t == 0 or t.bit_count() > 4 for t in traces):
            raise ValueError(f"Invalid trace size for mask {mask}")
        singleton_mask, base_four, triple_to_block, nonsing = 0, set(), {}, 0
        for ln, tr in enumerate(traces):
            pc = tr.bit_count()
            if pc == 1:
                singleton_mask |= tr
            else:
                if pc == 4:
                    base_four.add(nonsing)
                elif pc == 3:
                    triple_to_block[ln] = nonsing
                nonsing += 1
        decks[mask] = {
            "whole_planes": whole_planes,
            "traces": traces,
            "header": " ".join(map(str, traces)),
            "singleton_mask": singleton_mask,
            "base_four": frozenset(base_four),
            "triple_to_block": triple_to_block,
        }
    return decks


def validate_case_sig(sig: str, deck: dict) -> list[int]:
    parts = sig.split(" ")
    if not parts or any(not p or not p.isascii() or (p[0] == "0" and len(p) > 1) or not p.isdigit() for p in parts):
        raise ValueError(f"Non-canonical case signature: {sig!r}")
    nums = [int(p) for p in parts]
    length = nums[0]
    if length < 0 or length > 13 or len(nums) != length + 1:
        raise ValueError(f"Bad signature length: {sig!r}")
    traces = deck["traces"]
    remaining, seen = (1 << 26) - 1, set()
    for ln in nums[1:]:
        if ln < 0 or ln >= 130 or ln in seen:
            raise ValueError(f"Bad or duplicate line index {ln} in {sig!r}")
        seen.add(ln)
        tr = traces[ln]
        if not (2 <= tr.bit_count() <= 3) or (tr & remaining) != tr:
            raise ValueError(f"Invalid or overlapping trace {ln} in {sig!r}")
        remaining ^= tr
    if remaining.bit_count() + length != 13 or (remaining & ~deck["singleton_mask"]):
        raise ValueError(f"Invalid 13-part witness partition: {sig!r}")
    return nums[1:]


def four_roots_for_case(lines_used: list[int], deck: dict) -> frozenset[int]:
    triple = deck["triple_to_block"]
    extra = [triple[ln] for ln in lines_used if ln in triple]
    return deck["base_four"].union(extra) if extra else deck["base_four"]


def load_inputs(decks: dict[int, dict]) -> dict[int, list[str]]:
    text = lzma.decompress((HERE / "inputs.txt.xz").read_bytes()).decode("ascii")
    if not text or not text.endswith("\n"):
        raise ValueError("Inputs text is empty or missing trailing newline")
    lines, pos, out = text.splitlines(), 0, {}
    for mask, expected_n, _, _ in SPECS:
        if pos >= len(lines) or lines[pos] != f"MASK {mask} {expected_n}":
            raise ValueError(f"Bad mask header for {mask} at line {pos + 1}")
        pos += 1
        cases = lines[pos : pos + expected_n]
        pos += expected_n
        if len(cases) != expected_n or len(set(cases)) != expected_n:
            raise ValueError(f"Truncated or duplicate signatures in mask {mask}")
        deck = decks[mask]
        for sig in cases:
            validate_case_sig(sig, deck)
        out[mask] = cases
    if pos != len(lines):
        raise ValueError(f"Trailing data in inputs after line {pos}")
    return out


def parse_record(line: str, allow_cpu: bool = False):
    mat = (LIVE_RE if allow_cpu else DET_RE).fullmatch(line)
    if mat is None:
        raise ValueError(f"Rejected non-EXCLUDED or malformed verdict line: {line!r}")
    mask, cid = int(mat.group(1)), int(mat.group(2))
    parts, sing, froots, first, fparts, fres = (int(mat.group(i)) for i in range(3, 9))
    fail_str, nodes = mat.group(9).strip(), int(mat.group(10))
    if allow_cpu:
        cpu = float(mat.group(11))
        if not (math.isfinite(cpu) and cpu >= 0.0):
            raise ValueError(f"Invalid CPU value in line: {line!r}")
        det_line = line.rsplit(" cpu ", 1)[0]
    else:
        det_line = line
    if parts <= 0 or sing > parts or froots <= 0 or first >= 130 or fparts > parts or nodes <= 0:
        raise ValueError(f"Record bounds violated: {line!r}")
    fails, seen_anchors, fail_sum = [], set(), 0
    if fail_str:
        for tok in fail_str.split(" "):
            a, c = map(int, tok[7:].split("="))
            if a >= 130 or a == first or a in seen_anchors or c <= 0:
                raise ValueError(f"Invalid failure term {tok!r} in {line!r}")
            seen_anchors.add(a)
            fail_sum += c
            fails.append((a, c))
    if fail_sum != fres:
        raise ValueError(f"Failure sum {fail_sum} != first resolutions {fres} in {line!r}")
    return mask, cid, det_line, (parts, sing, froots, first, fparts, fres, tuple(fails), nodes)


def validate_records_text(
    text: str,
    expected_counts: dict[int, int],
    decks: dict[int, dict],
    cases_by_mask: dict[int, list[str]],
    *,
    require_ordered: bool = True,
    allow_cpu: bool = False,
) -> dict[int, list[tuple[str, tuple]]]:
    if not text or not text.endswith("\n"):
        raise ValueError("Records text is empty or truncated (missing trailing newline)")
    by_mask: dict[int, dict[int, tuple[str, tuple]]] = {m: {} for m in expected_counts}
    order_keys: list[tuple[int, int]] = []
    for raw_line in text.splitlines():
        mask, cid, det_line, parsed = parse_record(raw_line, allow_cpu=allow_cpu)
        if mask not in by_mask or cid >= expected_counts[mask]:
            raise ValueError(f"Unexpected mask or case id ({mask}, {cid})")
        if cid in by_mask[mask]:
            raise ValueError(f"Duplicate verdict for ({mask}, {cid})")
        roots = four_roots_for_case([int(x) for x in cases_by_mask[mask][cid].split(" ")[1:]], decks[mask])
        _, _, froots, first, _, _, fails, _ = parsed
        if froots != len(roots) or first not in roots or any(a not in roots for a, _ in fails):
            raise ValueError(f"Four-root mismatch against deck for ({mask}, {cid})")
        by_mask[mask][cid] = (det_line, parsed)
        order_keys.append((mask, cid))
    for mask, count in expected_counts.items():
        if len(by_mask[mask]) != count:
            missing = sorted(set(range(count)) - set(by_mask[mask]))[:5]
            raise ValueError(f"Incomplete case set for {mask}: {len(by_mask[mask])}/{count}, missing {missing}")
    if require_ordered:
        expected_order = [(m, cid) for m, count in expected_counts.items() for cid in range(count)]
        if order_keys != expected_order:
            raise ValueError("Records are not in canonical (mask, ascending id) order")
    return {m: [by_mask[m][cid] for cid in range(count)] for m, count in expected_counts.items()}


def load_records(decks: dict[int, dict], cases_by_mask: dict[int, list[str]]) -> dict[int, list[tuple[str, tuple]]]:
    raw = lzma.decompress((HERE / "records.txt.xz").read_bytes()).decode("ascii")
    return validate_records_text(raw, {m: n for m, n, _, _ in SPECS}, decks, cases_by_mask, require_ordered=True)


def expect_reject(label: str, fn, needle: str = "") -> None:
    try:
        fn()
    except (ValueError, AssertionError) as exc:
        if needle and needle not in str(exc):
            raise AssertionError(f"Negative control {label!r} raised {exc!r}, expected {needle!r}") from exc
        return
    raise AssertionError(f"Negative control FAILED (accepted mutation): {label}")


def run_offline_negative_controls(decks: dict[int, dict], cases_by_mask: dict[int, list[str]], records: dict) -> int:
    mask, expected = 8599646039, {8599646039: 159}
    base = [det for det, _ in records[mask]]
    base_text = "\n".join(base) + "\n"
    validate_records_text(base_text, expected, decks, cases_by_mask, require_ordered=True)
    r0 = base[0]
    assert "failed@68=3374 failed@13=13 EXCLUDED" in r0 and "first 88 " in r0
    roots0 = four_roots_for_case([int(x) for x in cases_by_mask[mask][0].split(" ")[1:]], decks[mask])
    non_root = next(i for i in range(130) if i not in roots0)

    mutations = [
        ("LIMIT timeout", "\n".join([f"{mask} case 0 LIMIT nodes 1"] + base[1:]) + "\n"),
        ("OPEN unresolved", "\n".join([r0.replace(" EXCLUDED ", " OPEN ")] + base[1:]) + "\n"),
        ("COUNTED row", "\n".join([r0.replace(" case ", " count ").replace(" failed@68=3374 failed@13=13 EXCLUDED ", " COUNTED ")] + base[1:]) + "\n"),
        ("partial truncated line", "\n".join([r0[:45]] + base[1:]) + "\n"),
        ("missing trailing newline", base_text[:-1]),
        ("missing case", "\n".join(base[:-1]) + "\n"),
        ("duplicate case (same length)", "\n".join([base[0], base[0]] + base[2:]) + "\n"),
        ("duplicate case (extra row)", base_text + base[-1] + "\n"),
        ("out-of-range case id", base_text + r0.replace(" case 0 ", " case 159 ") + "\n"),
        ("unexpected mask", base_text + r0.replace(f"{mask} ", "47851287 ") + "\n"),
        ("wrong failed sum", "\n".join([r0.replace("failed@68=3374", "failed@68=3373")] + base[1:]) + "\n"),
        ("repeated failure anchor", "\n".join([r0.replace("failed@68=3374", "failed@68=3373 failed@68=1")] + base[1:]) + "\n"),
        ("self-eliminating first anchor", "\n".join([r0.replace("failed@13=13", "failed@88=13")] + base[1:]) + "\n"),
        ("non-four-root failure anchor", "\n".join([r0.replace("failed@13=13", f"failed@{non_root}=13")] + base[1:]) + "\n"),
        ("wrong four-roots count", "\n".join([r0.replace("four-roots 28", "four-roots 27")] + base[1:]) + "\n"),
        ("zero nodes", "\n".join([re.sub(r"nodes \d+$", "nodes 0", r0)] + base[1:]) + "\n"),
        ("out-of-order rows", "\n".join([base[1], base[0]] + base[2:]) + "\n"),
    ]
    for label, mutated in mutations:
        expect_reject(label, lambda t=mutated: validate_records_text(t, expected, decks, cases_by_mask, require_ordered=True))

    nums = [int(x) for x in cases_by_mask[mask][0].split(" ")]
    four_ln = next(i for i, tr in enumerate(decks[mask]["traces"]) if tr.bit_count() == 4)
    expect_reject("duplicate line in witness signature", lambda: validate_case_sig(f"{nums[0]} {nums[1]} {nums[1]} " + " ".join(map(str, nums[3:])), decks[mask]))
    expect_reject("size-4 line in witness signature", lambda: validate_case_sig(f"{nums[0]} {four_ln} " + " ".join(map(str, nums[2:])), decks[mask]))
    expect_reject("live line missing cpu", lambda: parse_record(r0, allow_cpu=True))
    expect_reject("live LIMIT with cpu", lambda: parse_record(f"{mask} case 0 LIMIT nodes 1 cpu 0.001", allow_cpu=True))
    expect_reject("live non-finite cpu", lambda: parse_record(f"{r0} cpu nan", allow_cpu=True))
    return len(mutations) + 5


def read_in_dir(in_dir: Path, decks: dict[int, dict]) -> dict[int, list[str]]:
    out = {}
    for mask, expected_n, _, expected_sha in SPECS:
        raw = check_pin(in_dir / f"{mask}.in", expected_sha, f"{mask}.in")
        hdr, *rows = raw.decode("ascii").splitlines()
        if list(map(int, hdr.split())) != decks[mask]["traces"]:
            raise ValueError(f"{mask}.in header disagrees with reconstructed PG(3,3) line order")
        if not all(r.startswith(("10 ", "13 ")) for r in rows):
            raise ValueError(f"Unexpected row prefix in {mask}.in")
        cases = [r[3:] for r in rows if r.startswith("13 ")]
        if len(cases) != expected_n or len(set(cases)) != expected_n:
            raise ValueError(f"Bad 13-row count or duplicates in {mask}.in")
        for sig in cases:
            validate_case_sig(sig, decks[mask])
        out[mask] = cases
    return out


def compile_solvers() -> dict[str, Path]:
    BUILD.mkdir(exist_ok=True)
    cxx = os.environ.get("CXX", "c++")
    exes = {}
    for tag, src_name in SOLVER_SRC.items():
        check_pin(HERE / src_name, BUNDLE_PINS[src_name], src_name)
        exe = BUILD / f"check_{tag}"
        subprocess.run(
            ["nice", "-n", "19", cxx, "-O3", "-std=c++20", "-Wall", "-Wextra", "-Werror", "-UNDEBUG", str(HERE / src_name), "-o", str(exe)],
            check=True,
        )
        exes[tag] = exe
    return exes


def replay_solver(
    tag: str,
    exe: Path,
    plan: dict[int, list[int]],
    decks: dict[int, dict],
    cases_by_mask: dict[int, list[str]],
    records: dict[int, list[tuple[str, tuple]]],
    case_seconds: int,
    wall_seconds: int,
) -> tuple[int, int, float]:
    active = [(m, ids) for m, ids in plan.items() if ids]
    if not active:
        return 0, 0, 0.0
    if not (1 <= case_seconds <= 2000):
        raise ValueError(f"case_seconds must be in [1, 2000], got {case_seconds}")
    req_path, err_path = BUILD / f"request_{tag}.txt", BUILD / f"stderr_{tag}.txt"
    planned = set()
    with req_path.open("w", encoding="ascii") as req:
        for mask, ids in active:
            req.write(f"GROUP {mask} {decks[mask]['header']}\n")
            for cid in ids:
                if (mask, cid) in planned:
                    raise ValueError(f"Duplicate planned case {(mask, cid)}")
                planned.add((mask, cid))
                req.write(f"CASE {mask} {cid} {cases_by_mask[mask][cid]}\n")

    wall_end = int(time.time()) + wall_seconds
    t0, seen, total_fres, saw_controls = time.monotonic(), set(), 0, False
    with req_path.open("rb") as stdin_f, err_path.open("wb") as stderr_f:
        proc = subprocess.Popen(
            ["nice", "-n", "19", str(exe), str(case_seconds), str(wall_end)],
            stdin=stdin_f,
            stdout=subprocess.PIPE,
            stderr=stderr_f,
        )
        assert proc.stdout is not None
        try:
            for raw in proc.stdout:
                if not raw.endswith(b"\n"):
                    raise ValueError(f"Truncated stdout line from {tag}: {raw!r}")
                line = raw.decode("ascii")[:-1]
                if not saw_controls:
                    if line != CONTROLS_BANNER:
                        raise ValueError(f"Missing C++ controls banner from {tag}: {line!r}")
                    saw_controls = True
                    continue
                mask, cid, det_line, parsed = parse_record(line, allow_cpu=True)
                key = (mask, cid)
                if key not in planned or key in seen:
                    raise ValueError(f"Unexpected or duplicate case {key} from {tag}")
                if det_line != records[mask][cid][0]:
                    raise ValueError(f"Exact keyed mismatch on {key}:\n  got:      {det_line}\n  expected: {records[mask][cid][0]}")
                seen.add(key)
                total_fres += parsed[5]
            rc = proc.wait()
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait()
    if rc != 0 or not saw_controls or seen != planned:
        raise ValueError(f"Solver {tag} incomplete: rc={rc}, controls={saw_controls}, done={len(seen)}/{len(planned)}")
    direct_hits = err_path.read_text("ascii").count("direct partition control ")
    if direct_hits != len(active):
        raise ValueError(f"Expected {len(active)} direct partition controls in {tag} stderr, got {direct_hits}")
    return len(seen), total_fres, time.monotonic() - t0


def run_live_negative_controls(exes: dict[str, Path], decks: dict[int, dict], cases_by_mask: dict, records: dict) -> int:
    # 1) Wall-clock expired (wall_end in the past -> solver aborts with 0 cases completed) must be rejected.
    expect_reject(
        "live C++ wall-clock abort",
        lambda: replay_solver("neg", exes["alt"], {8599646039: [0]}, decks, cases_by_mask, records, 30, -10),
        needle="done=0/1",
    )
    # 2) Real per-case CPU timeout on hardest witness 26048868699:5130 (~20s case at 1s cap) must emit LIMIT and be rejected.
    expect_reject(
        "live C++ per-case LIMIT verdict",
        lambda: replay_solver("neg", exes["final_alt"], {26048868699: [5130]}, decks, cases_by_mask, records, 1, 60),
        needle="LIMIT",
    )
    # 3) Mutated expected nodes (+1) on 8599646039:0 must be rejected against live C++ output.
    det0, parsed0 = records[8599646039][0]
    bad_det = re.sub(r"nodes (\d+)$", lambda m: f"nodes {int(m.group(1)) + 1}", det0)
    bad_records = {8599646039: [(bad_det, parsed0)] + records[8599646039][1:]}
    expect_reject(
        "live C++ exact-keyed nodes mismatch",
        lambda: replay_solver("neg", exes["alt"], {8599646039: [0]}, decks, cases_by_mask, bad_records, 30, 60),
        needle="Exact keyed mismatch",
    )
    for scratch in (BUILD / "request_neg.txt", BUILD / "stderr_neg.txt"):
        if scratch.exists():
            scratch.unlink()
    return 3


def print_summary(records: dict[int, list[tuple[str, tuple]]], decks: dict[int, dict]) -> None:
    print(f"{'mask':>12s} {'solver':>9s} {'pl':>2s} {'cases':>6s} {'empty':>5s} {'partitions':>11s} {'first_res':>11s} {'max_fa':>6s} {'nodes':>12s}")
    totals = [0, 0, 0, 0, 0]
    for mask, _, solver, _ in SPECS:
        rows = records[mask]
        empty = sum(1 for _, p in rows if p[5] == 0)
        parts = sum(p[0] for _, p in rows)
        fres = sum(p[5] for _, p in rows)
        max_fa = max(len(p[6]) for _, p in rows)
        nodes = sum(p[7] for _, p in rows)
        for i, v in enumerate((len(rows), empty, parts, fres, nodes)):
            totals[i] += v
        print(f"{mask:12d} {solver:>9s} {decks[mask]['whole_planes']:2d} {len(rows):6d} {empty:5d} {parts:11d} {fres:11d} {max_fa:6d} {nodes:12d}")
    print(f"{'TOTAL':>12s} {'all13':>9s} {'--':>2s} {totals[0]:6d} {totals[1]:5d} {totals[2]:11d} {totals[3]:11d} {'--':>6s} {totals[4]:12d}")


def parse_case_selection(spec: str) -> dict[int, list[int]]:
    selected: dict[int, list[int]] = {}
    for item in spec.split(","):
        m, cid = map(int, item.strip().split(":"))
        if m not in SPEC_BY_MASK or not (0 <= cid < SPEC_BY_MASK[m][0]):
            raise ValueError(f"Invalid mask:id selection {item!r}")
        selected.setdefault(m, []).append(cid)
    return selected


def main() -> int:
    ap = argparse.ArgumentParser(description="Stand-alone replay & audit for independent 26-point exclusions.")
    ap.add_argument("mode", choices=("records", "sample", "full"))
    ap.add_argument("--in-dir", type=Path, help="Verify bundled inputs and headers against raw {mask}.in directory.")
    ap.add_argument("--mask", type=int, action="append", help="Restrict sample/full replay to specific mask(s).")
    ap.add_argument("--cases", type=str, help="Comma-separated mask:id list for sample mode.")
    ap.add_argument("--case-seconds", type=int, default=120, help="Per-case CPU limit passed to C++ solver.")
    ap.add_argument("--wall-seconds", type=int, default=7 * 86400, help="Wall-clock budget passed to C++ solver.")
    args = ap.parse_args()

    verify_bundle_pins()
    decks = build_decks()
    cases_by_mask = load_inputs(decks)
    records = load_records(decks, cases_by_mask)
    n_off = run_offline_negative_controls(decks, cases_by_mask, records)
    if args.in_dir:
        if read_in_dir(args.in_dir.resolve(), decks) != cases_by_mask:
            raise ValueError("Bundled inputs differ from --in-dir")
        print(f"IN-DIR CHECK PASSED against {args.in_dir}")
    print_summary(records, decks)
    print(f"RECORDS VERIFIED: {TOTAL_CASES} EXCLUDED cases across 13 masks; {n_off} offline negative controls passed.")
    if args.mode == "records":
        return 0

    exes = compile_solvers()
    if args.mode == "sample":
        n_live = run_live_negative_controls(exes, decks, cases_by_mask, records)
        if args.cases:
            chosen = parse_case_selection(args.cases)
        elif args.mask:
            for m in args.mask:
                if m not in SPEC_BY_MASK:
                    raise ValueError(f"Unknown mask {m}")
            chosen = {m: list(SAMPLE_CASES[m]) for m in args.mask}
        else:
            chosen = {m: list(SAMPLE_CASES[m]) for m, _, _, _ in SPECS}
    else:
        n_live = 0
        target_masks = args.mask if args.mask else [m for m, _, _, _ in SPECS]
        for m in target_masks:
            if m not in SPEC_BY_MASK:
                raise ValueError(f"Unknown mask {m}")
        chosen = {m: list(range(SPEC_BY_MASK[m][0])) for m in target_masks}

    total_done = total_fres = 0
    total_wall = 0.0
    for tag in ("alt", "final_alt"):
        sub = {m: chosen[m] for m, _, s, _ in SPECS if s == tag and m in chosen}
        done, fres, wall = replay_solver(tag, exes[tag], sub, decks, cases_by_mask, records, args.case_seconds, args.wall_seconds)
        if done:
            print(f"REPLAY {tag}: {done} cases, {fres} first resolutions exact-matched in {wall:.2f}s wall (direct controls OK)")
        total_done += done
        total_fres += fres
        total_wall += wall

    note = f"; {n_live} live negative controls passed" if n_live else ""
    print(f"{args.mode.upper()} PASSED: {total_done} cases, {total_fres} first resolutions exact-matched in {total_wall:.2f}s wall{note}.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
