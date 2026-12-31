#!/usr/bin/env python3
"""Compare stream startup, live seeks and underruns on one stable output."""

import argparse
import csv
from itertools import product
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("out", type=Path, help="New directory for logs and streams.csv")
    parser.add_argument("--stall-ms", type=int, default=250)
    args = parser.parse_args()
    if not 1 <= args.stall_ms <= 2000:
        parser.error("--stall-ms must be between 1 and 2000")

    args.out.mkdir()
    baseline = None
    writer = None
    with (args.out / "streams.csv").open("x", encoding="utf-8", newline="") as output:
        for speed, prefill, blocked in product((1, 4), (0, 2048, 4095, 4096, 32768), range(3)):
            log = args.out / f"{speed}-{prefill}-{blocked}.log"
            stall = args.stall_ms if blocked else 0
            cmd = [args.probe.resolve(), "--wait", *map(str, (speed, prefill, blocked, stall))]
            print(log.name, flush=True)
            with log.open("xb") as f:
                subprocess.run(cmd, stdout=f, stderr=subprocess.STDOUT, check=True, timeout=30)
            lines = log.read_text(encoding="utf-8").splitlines()
            endpoints = [line for line in lines if line.startswith("output=")]
            if baseline is None:
                baseline = endpoints
            if len(endpoints) != 1 or endpoints != baseline:
                raise RuntimeError(f"Missing or changed output settings in {log}")
            rows = [dict(field.split("=", 1) for field in line.split())
                    for line in lines if line.startswith("phase=") and " stream=" in line]
            keys = [(row["phase"], int(row["stream"])) for row in rows]
            if lines[-1] != "PASS" or keys != list(product(("start", "seek"), range(8))):
                raise RuntimeError(f"Incomplete readings in {log}")
            if writer is None:
                writer = csv.writer(output, lineterminator="\n")
                fields = tuple(rows[0])
                writer.writerow(("speed", "prefill", "delayed", "requested_stall_ms", *fields))
            for row in rows:
                writer.writerow((speed, prefill, blocked, stall, *(row[k] for k in fields)))
            output.flush()


if __name__ == "__main__":
    main()
