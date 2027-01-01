#!/usr/bin/env python3
"""Measure the first SE and track in fresh processes on the same default output."""

import argparse
import csv
from itertools import product
from pathlib import Path
from statistics import median
import subprocess

TIMES = ("prep_ms", "call_ms", "pcm_ms")
FORMAT = ("backend_hz", "period", "ma_resampler", "wasapi_buffer", "shared_mix_hz", "mix_hr")


def measure(probe, source, mode, delay):
    result = subprocess.run(
        [probe, "--startup", source, mode, str(delay)], stdout=subprocess.PIPE,
        text=True, timeout=30, check=True)
    lines = result.stdout.splitlines()
    outputs = [line for line in lines if line.startswith("output=")]
    samples = [line for line in lines if line.startswith("prep_ms=")]
    if (not lines or lines[-1] != "PASS" or len(outputs) != 1 or len(samples) != 1):
        raise RuntimeError(f"Expected one output and one complete sample\n{result.stdout}")
    row = dict(field.split("=", 1) for field in (samples[0] + " " + outputs[0]).split())
    if not {"backend_hz", "period", "ma_resampler"}.issubset(row):
        raise RuntimeError(f"Incomplete output settings\n{outputs[0]}")
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("probe", type=Path)
    parser.add_argument("csv", type=Path, help="New file for individual observations")
    parser.add_argument("--trials", type=int, default=12, help="Fresh processes per condition")
    args = parser.parse_args()
    if args.trials < 1:
        parser.error("Expected at least one trial")

    cases = list(product(("se", "track"), ("idle", "prepared", "running")))
    samples = {case: [] for case in cases}
    baseline = None
    with args.csv.open("x", newline="", encoding="utf-8") as output:
        writer = csv.writer(output, lineterminator="\n")
        writer.writerow(("trial", "source", "mode", "delay_us", *TIMES, *FORMAT))
        for i in range(args.trials):
            # Rotate the first condition. Vary the delay to avoid a fixed callback phase.
            offset = i % len(cases)
            delay = 12000 + (i * 7919) % 17000
            for source, mode in cases[offset:] + cases[:offset]:
                row = measure(args.probe.resolve(), source, mode, delay)
                settings = tuple(row.get(key, "") for key in FORMAT)
                writer.writerow((i + 1, source, mode, delay, *(row[key] for key in TIMES), *settings))
                output.flush()
                if baseline is None:
                    baseline = settings
                if settings != baseline:
                    raise RuntimeError(f"Output settings changed during comparison. Inspect {args.csv}")
                samples[source, mode].append(row)

    print("source mode n median_prep_ms median_call_ms median_pcm_ms max_call_ms")
    for (source, mode), rows in samples.items():
        times = [median(float(row[key]) for row in rows) for key in TIMES]
        times.append(max(float(row["call_ms"]) for row in rows))
        print(source, mode, len(rows), *(f"{t:.4f}" for t in times))


if __name__ == "__main__":
    main()
