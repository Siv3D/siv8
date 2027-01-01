#!/usr/bin/env python3
"""Measure input sampling through Metal presentation on an Apple Silicon Mac."""

import argparse
import csv
import itertools
import math
from pathlib import Path
import platform
import statistics
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "app-dev"))
import check
import run as app

DEFAULT_MODES = ("baseline", "fixed2", "interval", "explicit", "default")
OPTIONS = {"smooth": "-DSIV3D_BENCH_SMOOTH", "explicit": "-DSIV3D_BENCH_LOW_LATENCY"}


def variant_for(mode):
    # The interval-only experiment needs LowLatency's adaptive limit.
    if mode == "interval":
        return "explicit"
    return mode if mode in OPTIONS else "default"


def build(work, log, modes, long_cooldown):
    products = ROOT / "Siv3D/lib/macOS/siv3d"
    if not (products / "libSiv3D.a").is_file():
        raise ValueError("Build the current Release engine first with CONFIGURATION=Release ./macOS/run-tests.sh")

    libraries, shaders = app.project_inputs(products)
    src = ROOT / "Siv3D/src"
    flags = [*check.compiler_command("macos"), "-Os", "-DNDEBUG", "-I", src]
    mac = src / "Siv3D-Platform/macOS"
    # Override only the two instrumented translation units before linking the archive.
    objects = []
    for source in (mac / "Siv3D/Renderer/Metal/CRenderer_Metal.mm",
                   mac / "Siv3D/Cursor/CCursor.mm", HERE / "Benchmark.mm"):
        obj = work / (source.stem + ".o")
        app.build_step(log, source.name, [
            *flags, "-DSIV3D_METAL_PACING_BENCHMARK", "-D_GLFW_COCOA",
            "-I", HERE, "-I", mac, "-I", src / "Siv3D-Platform/macOS_Linux",
            "-I", src / "ThirdParty", "-c", source, "-o", obj])
        objects.append(obj)

    binaries = {}
    for mode in modes:
        variant = variant_for(mode)
        if variant in binaries:
            continue
        directory = work / variant
        directory.mkdir()
        binary, resources = app.prepare_bundle(directory, log)
        app.build_step(log, "Metal", ["xcrun", "--sdk", "macosx", "metal",
                       f"-mmacosx-version-min={app.MIN_OS}", *shaders, "-o", resources / "default.metallib"])
        option = [OPTIONS[variant]] if variant in OPTIONS else []
        if long_cooldown:
            option.append("-DSIV3D_BENCH_LONG_COOLDOWN")
        app.build_step(log, variant, [*flags, *option, HERE / "Main.cpp", *objects, *libraries,
                       "-lobjc", "-Wl,-dead_strip", "-Wl,-rpath,@executable_path/../Frameworks", "-o", binary])
        binaries[variant] = binary, directory
    return binaries


def frames(output):
    previous = None
    previous_phase = None
    for index, row in enumerate(csv.reader(line for line in output.splitlines() if line.startswith("frame,"))):
        _, frame, phase, delay, layers, visible, vsync, limit, *times = row
        wait, ready, slot, sample, acquire, acquired, submit, presented, gpu, delta = map(float, times)
        if int(frame) != index or not (0 < wait <= ready <= slot <= sample <= acquire <= acquired <= submit):
            raise ValueError(f"Missing or out-of-order timing hooks on frame {frame}")
        if phase != previous_phase or visible == "0":
            previous = None
        previous_phase = phase
        status = {-2: "nil", -1: "missing", 0: "zero"}.get(presented, "shown")
        valid = visible == "1" and presented > 0
        # A zero timestamp can mark a dropped drawable. Keep the gap to the next visible presentation.
        latency = (presented - sample) * 1000 if valid else None
        gap = (presented - previous) * 1000 if valid and previous else None
        if valid:
            previous = presented
        yield dict(frame=index, phase=phase, delay_ms=delay, layers=layers, visible=visible,
                   vsync=vsync, limit=limit, status=status, sample_s=sample, submit_s=submit,
                   presented_s=presented if presented > 0 else None, latency_ms=latency, gap_ms=gap,
                   presentation_wait_ms=(ready - wait) * 1000, slot_wait_ms=(slot - ready) * 1000,
                   next_drawable_ms=(acquired - acquire) * 1000, gpu_ms=gpu * 1000 if gpu >= 0 else None,
                   scene_delta_ms=delta * 1000)


def summarize(rows, hz):
    def percentile(values, fraction):
        return sorted(values)[math.ceil(len(values) * fraction) - 1] if values else None

    for phase, group in itertools.groupby(rows, lambda row: row["phase"]):
        records = list(group)
        latency = [r["latency_ms"] for r in records if r["latency_ms"] is not None]
        gaps = [r["gap_ms"] for r in records if r["gap_ms"] is not None]
        counts = {key: sum(r["status"] == key for r in records) for key in ("nil", "missing", "zero")}
        long_gaps = streak = longest = 0
        if hz:
            for r in records:
                if r["visible"] == "0":
                    streak = 0
                elif r["gap_ms"] is not None:
                    late = r["gap_ms"] > 1500 / hz
                    long_gaps += late
                    streak = (streak + 1) if late else 0
                    longest = max(longest, streak)
        yield dict(phase=phase, frames=len(records), hidden=sum(r["visible"] == "0" for r in records),
                   **counts, latency_median_ms=statistics.median(latency) if latency else None,
                   latency_p95_ms=percentile(latency, 0.95), gap_p95_ms=percentile(gaps, 0.95),
                   gap_p99_ms=percentile(gaps, 0.99), intervals=len(gaps), hz=hz,
                   long_gaps=long_gaps if hz else None, longest_streak=longest if hz else None)


def write(file, mode, trial, records):
    writer = csv.DictWriter(file, fieldnames=["mode", "trial", *records[0]], lineterminator="\n")
    if not file.tell():
        writer.writeheader()
    for record in records:
        row = {k: round(v, 6) if k.endswith("_ms") and isinstance(v, float) else v
               for k, v in record.items()}
        writer.writerow(dict(mode=mode, trial=trial, **row))
    file.flush()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True, help="new or empty directory outside the checkout")
    parser.add_argument("--modes", nargs="+", choices=(*DEFAULT_MODES, "smooth"), default=DEFAULT_MODES)
    parser.add_argument("--hz", type=float, help="known fixed refresh rate for counting gaps longer than 1.5 periods")
    parser.add_argument("--rounds", type=int, default=1, help="reverse order on alternate rounds")
    duration = parser.add_mutually_exclusive_group()
    duration.add_argument("--quick", action="store_true", help="short smoke check, unsuitable for recovery measurements")
    duration.add_argument("--long-cooldown", action="store_true", help="observe 600 light frames after mixed load")
    args = parser.parse_args()
    if sys.platform != "darwin" or platform.machine() != "arm64":
        parser.error("Requires Apple Silicon macOS")
    if args.hz is not None and not (math.isfinite(args.hz) and args.hz > 0):
        parser.error("--hz must be positive and finite")
    if args.rounds < 1 or len(set(args.modes)) != len(args.modes):
        parser.error("Use at least one round and list each mode only once")
    if args.output.resolve().is_relative_to(ROOT):
        parser.error("--output must be outside the checkout")
    out = app.output_directory(args.output)
    with tempfile.TemporaryDirectory(prefix="siv8-metal-") as temp:
        binaries = build(Path(temp), out / "build.log", args.modes, args.long_cooldown)
        with (out / "frames.csv").open("w", newline="") as data, (out / "summary.csv").open("w", newline="") as stats:
            for trial in range(1, args.rounds + 1):
                for mode in args.modes if trial % 2 else reversed(args.modes):
                    binary, directory = binaries[variant_for(mode)]
                    print(f"Run {trial}/{args.rounds} {mode}", flush=True)
                    command = [binary, mode] + (["quick"] if args.quick else [])
                    with (out / "run.log").open("ab") as log:
                        result = subprocess.run(command, cwd=directory, timeout=120, check=True,
                                                stdout=subprocess.PIPE, stderr=log, text=True)
                    rows = list(frames(result.stdout))
                    if not rows or rows[-1]["phase"] != "vsync_on":
                        raise ValueError(f"Run interrupted or no measurements for {mode}")
                    write(data, mode, trial, rows)
                    write(stats, mode, trial, list(summarize(rows, args.hz)))
                    if not any(r["latency_ms"] is not None for r in rows if r["phase"] == "light"):
                        raise ValueError("No visible light-load presentations. Keep the window in view.")
    print(f"Results in {out}")


if __name__ == "__main__":
    try:
        main()
    except (app.BuildError, OSError, ValueError, subprocess.SubprocessError) as error:
        sys.exit(str(error))
