"""Build and replay the verifier on one worker, with time and memory watchdogs."""

from pathlib import Path
import os
import resource
import subprocess
import sys
import tempfile
import time


GIB = 1 << 30
MAX_SECONDS = 15 * 60
SOURCE = Path(__file__).resolve().with_name("verifier.cpp")


def run(binary, started, max_seconds):
    command = ["/usr/bin/nice", "-n", "18", str(binary)]
    with subprocess.Popen(command) as child:
        try:
            while child.poll() is None:
                if time.monotonic() - started >= max_seconds:
                    raise RuntimeError(f"verifier exceeded {max_seconds} seconds")
                status = subprocess.run(
                    ["/bin/ps", "-o", "ni=,rss=", "-p", str(child.pid)],
                    text=True, capture_output=True,
                )
                if status.returncode:
                    if child.poll() is None:
                        raise RuntimeError(f"could not monitor verifier: {status.stderr.strip()}")
                    break
                priority, rss_kib = map(int, status.stdout.split())
                if priority < 18:
                    raise RuntimeError(f"verifier runs at niceness {priority}, expected at least 18")
                if rss_kib * 1024 >= GIB:
                    raise RuntimeError("verifier reached the 1 GiB RSS limit")
                time.sleep(0.2)
        finally:
            if child.poll() is None:
                child.kill()
            result = child.wait()
    if result:
        raise SystemExit(result)
    maximum_rss = resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss
    if sys.platform != "darwin":
        maximum_rss *= 1024
    if maximum_rss >= GIB:
        raise RuntimeError("peak child RSS reached 1 GiB")
    print(f"Elapsed {time.monotonic() - started:.2f} s, peak child RSS {maximum_rss} bytes")


def main():
    started = time.monotonic()
    mode = sys.argv[1:]
    if mode == []:
        source, max_seconds = SOURCE, MAX_SECONDS
    elif mode == ["swaps"]:
        source, max_seconds = SOURCE.with_name("swaps.cpp"), 8 * 60
    else:
        raise SystemExit("usage: replay.py [swaps]")
    with tempfile.TemporaryDirectory(prefix="two30-") as directory:
        binary = Path(directory) / "verifier"
        subprocess.run(
            ["/usr/bin/nice", "-n", "18", os.environ.get("CXX", "c++"), "-std=c++20", "-O3",
             "-Wall", "-Wextra", "-Werror", str(source), "-o", str(binary)],
            check=True, timeout=30,
        )
        run(binary, started, max_seconds)


if __name__ == "__main__":
    main()
