#!/usr/bin/env python3
"""Build and launch a standalone siv8 C++ source or a manual program on macOS."""

from __future__ import annotations

import argparse
from fractions import Fraction
import hashlib
import json
import math
import os
from pathlib import Path
import platform
import plistlib
import re
import shlex
import shutil
import signal
import struct
import subprocess
import sys
import tempfile
from time import perf_counter, sleep

import check


MAC = check.ROOT / "macOS"
PROJECT = MAC / "OpenSiv3D.xcodeproj"
APP_NAME = "Siv3D-Sample"
MIN_OS = "14.6"
# Version 2 adds recording plans and the video writer registration hook.
ENGINE_CACHE_VERSION = b"2\n"
MAX_FRAMES = 2**31 - 1


class BuildError(Exception):
    def __init__(self, message, diagnostics=""):
        super().__init__(message)
        self.diagnostics = diagnostics


def recording_frames(duration, fps):
    if re.fullmatch("[0-9]+f", duration):
        count = int(duration[:-1])
    elif re.fullmatch(r"(?:[0-9]+(?:\.[0-9]+)?|\.[0-9]+)s", duration):
        # Round the exact decimal up once. A float can turn 0.55 * 100 into 55.00000000000001.
        count = math.ceil(Fraction(duration[:-1]) * fps)
    else:
        raise ValueError("--record expects seconds or whole frames, e.g. 1.5s or 90f")
    if not 1 <= count <= MAX_FRAMES:
        raise ValueError(f"--record must span between 1 and {MAX_FRAMES} frames")
    return count


def frame_plan(frames, fixed_fps, capture, *, record=None, record_format=None, start_frame=None):
    """Normalize the runner's finite execution options before building anything."""
    def integer(option, text, minimum=1, maximum=MAX_FRAMES):
        if re.fullmatch("[0-9]+", text):
            value = int(text)
            if minimum <= value <= maximum:
                return value
        raise ValueError(f"{option} expects integers from {minimum} to {maximum}")

    if record is None and (record_format is not None or start_frame is not None):
        raise ValueError("--format and --start-frame require --record")
    if frames is None and capture is None and record is None:
        if fixed_fps is not None:
            raise ValueError("--fixed-fps requires --frames, --capture or --record")
        return None
    indices = []
    if capture is not None:
        indices = sorted({integer("--capture", item.strip(), 0, MAX_FRAMES - 1)
                          for item in capture.split(",")})
    required = indices[-1] + 1 if indices else 0
    plan = {"version": 1, "capture": indices}
    if fixed_fps is not None:
        plan["fixedFPS"] = integer("--fixed-fps", fixed_fps)
    if record is not None:
        start = integer("--start-frame", start_frame, 0, MAX_FRAMES - 1) if start_frame is not None else 0
        count = recording_frames(record, plan.setdefault("fixedFPS", 60))
        if start + count > MAX_FRAMES:
            raise ValueError(f"--start-frame plus --record exceeds {MAX_FRAMES} frames")
        plan["version"] = 2
        plan["record"] = {"format": record_format or "mp4", "start": start, "count": count}
        required = max(required, start + count)
    plan["frames"] = integer("--frames", frames) if frames is not None else required
    if plan["frames"] < required:
        raise ValueError(f"--frames must be at least {required} to cover all requested frames")
    return plan


def select_program(path, number):
    programs = check.load_programs(path)
    if number is None and len(programs) == 1:
        number = 1
    if number is None or not 1 <= number <= len(programs):
        options = "\n".join(f"  --program {i}  {p.label}" for i, p in enumerate(programs, 1))
        raise ValueError(f"Choose one program:\n{options}")
    program = programs[number - 1]
    if program.target and program.target != "macos":
        raise ValueError(f"{program.label} is for {program.target} only")
    return program


def output_directory(path):
    if path is None:
        return Path(tempfile.mkdtemp(prefix="siv8-app-")).resolve()
    path = path.resolve()
    for asset in ("engine", "dll/dll", "example"):
        if path.is_relative_to(MAC / "App" / asset):
            raise ValueError(f"Output cannot be inside the source assets: {path}")
    path.mkdir(parents=True, exist_ok=True)
    if any(path.iterdir()):
        raise ValueError(f"Output directory is not empty: {path}")
    return path


def project_inputs(products):
    """Follow the app target's actual link order and Metal source membership."""
    document = subprocess.check_output(
        ["plutil", "-convert", "json", "-o", "-", PROJECT / "project.pbxproj"])
    objects = json.loads(document)["objects"]
    target = next(obj for obj in objects.values()
                  if obj["isa"] == "PBXNativeTarget" and obj["name"] == "Siv3D-Test")
    parents = {child: key for key, group in objects.items() if group["isa"] == "PBXGroup"
               for child in group["children"]}

    def files(phase_type):
        phase = next((objects[key] for key in target["buildPhases"]
                      if objects[key]["isa"] == phase_type), None)
        if phase is None:
            raise BuildError(f"Missing {phase_type} in the Siv3D-Test target of {PROJECT}")
        for entry in phase["files"]:
            key = objects[entry]["fileRef"]
            ref = objects[key]
            path = Path(ref["path"])
            if ref["sourceTree"] == "BUILT_PRODUCTS_DIR":
                yield products / path
            elif ref["sourceTree"] == "SDKROOT":
                yield path
            else:
                while key in parents:
                    key = parents[key]
                    path = objects[key].get("path", "") / path
                yield (MAC / path).resolve()

    libraries = []
    for path in files("PBXFrameworksBuildPhase"):
        if path.suffix == ".framework":
            libraries.extend(["-framework", path.stem])
        else:
            libraries.append(path)
    metal = [path for path in files("PBXSourcesBuildPhase") if path.suffix == ".metal"]
    if not libraries or not metal:
        raise BuildError(f"Missing link or Metal inputs in {PROJECT}")
    return libraries, metal


def build_step(log, label, command):
    """Keep the command and full diagnostics, with short actionable console output."""
    with log.open("ab") as stream:
        stream.write(f"\n[{label}] {shlex.join(list(map(str, command)))}\n".encode())
        stream.flush()
        offset = stream.tell()
        result = subprocess.run(command, cwd=check.ROOT, stdout=stream, stderr=subprocess.STDOUT)
    if result.returncode:
        with log.open("rb") as stream:
            stream.seek(offset)
            diagnostics = stream.read().decode("utf-8", "replace")
        lines = diagnostics.splitlines()
        first = next((i for i, line in enumerate(lines)
                      if "error:" in line or line.startswith("Undefined symbols")
                      or (line.startswith("ld: ") and not line.startswith("ld: warning:"))),
                     max(0, len(lines) - 12))
        summary = "\n".join(lines[first:first + 12])
        raise BuildError(f"{label} failed ({result.returncode})\n{summary}\nFull log: {log}", diagnostics)


def compile_program(program, work, log, use_pch):
    flags = check.compiler_command("macos")
    pch = None
    if use_pch and check.PREFIX.match(program.source):
        pch, state = check.prepare_pch(flags, Path(tempfile.gettempdir()))
        print(f"PCH: {state}", flush=True)

    source = program.path.absolute()
    if program.line:
        name = str(source).replace("\\", "\\\\").replace('"', '\\"')
        flags += ["-iquote", source.parent]
        source = work / "Main.cpp"
        source.write_bytes(f'#line {program.line} "{name}"\n{program.source}'.encode())

    obj = work / "Main.o"
    inputs = ["-c", source, "-o", obj]
    if pch:
        try:
            build_step(log, "C++", [*flags, "-include-pch", pch, *inputs])
            return obj
        except BuildError as error:
            if str(pch) not in error.diagnostics and not re.search(
                    r"^fatal error: .*?(PCH|precompiled header|AST file)", error.diagnostics, re.MULTILINE):
                raise
            check.discard_cache(pch)
            print("Rejected PCH, compiling without it.", file=sys.stderr)
    build_step(log, "C++", [*flags, *inputs])
    return obj


def compile_automation(work, log):
    # Opt in before the engine starts, without changing Main.cpp or the app's arguments.
    source = work / "AppAutomation.cpp"
    source.write_text("""namespace s3d::Internal { void EnableAppAutomation() noexcept; }
namespace { const bool enabled = (s3d::Internal::EnableAppAutomation(), true); }
""")
    obj = work / "AppAutomation.o"
    build_step(log, "App automation", [*check.compiler_command("macos"), "-c", source, "-o", obj])
    return obj


def compile_video_writer(work, log):
    source = Path(__file__).resolve().with_name("record_macos.mm")
    obj = work / "record_macos.o"
    build_step(log, "MP4 writer", [
        "xcrun", "--sdk", "macosx", "clang++", "-std=c++2b", "-fobjc-arc", "-O2",
        f"-mmacosx-version-min={MIN_OS}", "-I", check.ROOT / "Siv3D/src",
        "-I", check.INCLUDE, "-I", check.INCLUDE / "ThirdParty", "-c", source, "-o", obj])
    return obj


def prepare_bundle(output, log):
    contents = output / f"{APP_NAME}.app" / "Contents"
    resources = contents / "Resources"
    binary = contents / "MacOS" / APP_NAME
    binary.parent.mkdir(parents=True)
    resources.mkdir()
    (contents / "Frameworks").mkdir()
    template = (MAC / "Info.plist").read_text()
    for key, value in {"EXECUTABLE_NAME": APP_NAME, "PRODUCT_NAME": APP_NAME,
                       "PRODUCT_BUNDLE_IDENTIFIER": "siv3d.Siv3D-Sample",
                       "MACOSX_DEPLOYMENT_TARGET": MIN_OS}.items():
        template = template.replace(f"$({key})", value)
    (contents / "Info.plist").write_bytes(plistlib.dumps(plistlib.loads(template.encode())))
    shutil.copyfile(MAC / "icon.icns", resources / "icon.icns")
    # Clone on APFS. Symlinks would expose the checkout to writes from the sample.
    for src, dest in [("engine", resources), ("dll/dll", contents / "Frameworks"),
                      ("example", output)]:
        build_step(log, "Assets", ["/bin/cp", "-cR", MAC / "App" / src, dest])
    return binary, resources


def check_engine_cache(ready, products, libraries):
    if (not ready.is_file() or ready.read_bytes() != ENGINE_CACHE_VERSION
            or any(not lib.is_file() for lib in libraries
                   if isinstance(lib, Path) and lib.parent == products)):
        raise BuildError("No compatible engine build. Run once without --reuse-engine.")


def build(program, output, use_pch, reuse_engine, plan):
    import fcntl

    checkout = hashlib.sha256(os.fsencode(check.ROOT)).hexdigest()[:16]
    cache = Path(tempfile.gettempdir()).resolve() / f"siv8-run-{checkout}"
    cache.mkdir(mode=0o700, exist_ok=True)
    products = cache / "lib"
    log = output / "build.log"
    # Claim an explicitly shared output directory before two callers can write to it.
    log.touch(exist_ok=False)
    started = perf_counter()
    with tempfile.TemporaryDirectory(dir=output) as scratch:
        work = Path(scratch)
        # Reject invalid caller code before starting a potentially cold engine build.
        objects = [compile_program(program, work, log, use_pch)]
        if plan is not None:
            objects.append(compile_automation(work, log))
        try:
            libraries, shaders = project_inputs(products)
        except (StopIteration, KeyError) as error:
            raise BuildError(f"Cannot read the Siv3D-Test link and Metal inputs from {PROJECT}") from error
        if plan and plan.get("record", {}).get("format") == "mp4":
            objects.append(compile_video_writer(work, log))
            for framework in ("AVFoundation", "CoreMedia", "CoreVideo", "Foundation"):
                if framework not in libraries:
                    libraries.extend(["-framework", framework])
        binary, resources = prepare_bundle(work, log)
        build_step(log, "Metal", ["xcrun", "--sdk", "macosx", "metal",
                                  f"-mmacosx-version-min={MIN_OS}", *shaders,
                                  "-o", resources / "default.metallib"])
        print(f"Engine: {cache} ({'reuse' if reuse_engine else 'incremental build'})", flush=True)
        # Serialize access to the shared Xcode build database and both archives.
        with (cache / "build.lock").open("a") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX)
            ready = cache / "engine.ready"
            if reuse_engine:
                check_engine_cache(ready, products, libraries)
            else:
                ready.unlink(missing_ok=True)
                build_step(log, "Engine", [
                    "xcodebuild", "-quiet", "-project", PROJECT, "-scheme", "Siv3D",
                    "-configuration", "Release", "-destination", "platform=macOS,arch=arm64",
                    "-derivedDataPath", cache / "DerivedData", f"CONFIGURATION_BUILD_DIR={products}",
                    "CODE_SIGNING_ALLOWED=NO", "build"])
                ready.write_bytes(ENGINE_CACHE_VERSION)
            build_step(log, "Link", [
                "xcrun", "--sdk", "macosx", "clang++", f"-mmacosx-version-min={MIN_OS}",
                *objects, *libraries, "-lobjc", "-Wl,-dead_strip",
                "-Wl,-rpath,@executable_path/../Frameworks", "-o", binary])
        (work / "example").rename(output / "example")
        app = binary.parents[2]
        app.rename(output / app.name)
    print(f"Built: {output / app.name} ({perf_counter() - started:.2f}s)", flush=True)
    return output / binary.relative_to(work)


def launch(binary, output, arguments, timeout):
    log = output / "run.log"
    print(f"Running: {log}", flush=True)
    with log.open("wb") as stream, subprocess.Popen(
            [binary, *arguments], cwd=output, stdout=stream, stderr=subprocess.STDOUT,
            start_new_session=True) as process:
        try:
            status = process.wait(timeout)
        except (subprocess.TimeoutExpired, KeyboardInterrupt) as error:
            # Only signal the process group created for this launch.
            if process.returncode is None:
                try:
                    os.killpg(process.pid, signal.SIGTERM)
                    sleep(0.25)
                    os.killpg(process.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
                except PermissionError:
                    # macOS returns EPERM when only an unreaped child remains in the group.
                    if process.poll() is None:
                        raise
            process.wait()
            if isinstance(error, KeyboardInterrupt):
                print("Interrupted.", file=sys.stderr)
                return 130
            print(f"Timed out after {timeout:g}s. See {log}", file=sys.stderr)
            return 124
    if status:
        with log.open("rb") as stream:
            stream.seek(max(0, log.stat().st_size - 4096))
            tail = stream.read().decode("utf-8", "replace").splitlines()[-10:]
        print("\n".join(tail), file=sys.stderr)
        print(f"App exited with status {status}. See {log}", file=sys.stderr)
    return status if status >= 0 else 128 - status


def image_size(metadata, label):
    size = (metadata.get("width"), metadata.get("height"))
    if any(type(n) is not int or n <= 0 for n in size):
        raise ValueError(f"Invalid dimensions for {label}")
    return size


def verify_png(path, size):
    # Check the signature, IHDR dimensions and end marker without decoding every image.
    with path.open("rb") as stream:
        header = stream.read(24)
        if (len(header) != 24 or header[:16] != b"\x89PNG\r\n\x1a\n\0\0\0\rIHDR"
                or struct.unpack(">II", header[16:]) != size):
            raise ValueError(f"Invalid PNG or unexpected dimensions for {path.name}")
        stream.seek(-12, os.SEEK_END)
        if stream.read(12) != b"\0\0\0\0IEND\xaeB\x60\x82":
            raise ValueError(f"Incomplete PNG for {path.name}")


def verify_recording(directory, plan, recording):
    if not isinstance(recording, dict):
        raise ValueError("Missing recording in result.json")
    for key, value in (plan["record"] | {"fps": plan["fixedFPS"]}).items():
        if type(recording.get(key)) is not type(value) or recording[key] != value:
            raise ValueError(f"Recording {key} does not match the plan")
    size = image_size(recording, "recording")
    start = recording["start"]
    indices = range(start, start + recording["count"])
    if recording["format"] == "mp4":
        if recording.get("file") != "recording.mp4":
            raise ValueError("Expected recording.mp4 in result.json")
        with (directory / "recording.mp4").open("rb") as stream:
            header = stream.read(12)
            if len(header) != 12 or header[4:8] != b"ftyp":
                raise ValueError("Invalid MP4 header in recording.mp4")
    else:
        for index in indices:
            verify_png(directory / f"frame-{index:06d}.png", size)
    return indices, size


def verify_result(directory, plan):
    record = directory / "result.json"
    if not record.is_file():
        raise ValueError(f"No result.json confirming {plan['frames']} completed frames")
    result = json.loads(record.read_bytes())
    if (not isinstance(result, dict) or type(result.get("version")) is not int
            or result["version"] != plan["version"]):
        raise ValueError("Invalid result.json version")
    if (type(result.get("completedFrames")) is not int
            or result["completedFrames"] != plan["frames"]):
        raise ValueError(f"Expected {plan['frames']} completed frames in result.json")
    captures = result.get("captures")
    if not isinstance(captures, list) or len(captures) != len(plan["capture"]):
        raise ValueError("Capture list in result.json does not match the plan")
    if "record" in plan:
        recorded, recording_size = verify_recording(directory, plan, result.get("record"))
    for index, capture in zip(plan["capture"], captures):
        name = f"frame-{index:06d}.png"
        if (not isinstance(capture, dict) or type(capture.get("frame")) is not int
                or capture["frame"] != index or capture.get("file") != name):
            raise ValueError(f"Expected {name} for frame {index} in result.json")
        for key in ("appTime", "sceneTime"):
            value = capture.get(key)
            if type(value) not in (int, float) or not 0 <= value <= sys.float_info.max:
                raise ValueError(f"Invalid {key} for frame {index}")
        size = image_size(capture, name)
        if "record" in plan and index in recorded:
            if size != recording_size:
                raise ValueError(f"Dimensions for {name} differ from the recording")
            if plan["record"]["format"] == "png":
                continue  # Already checked as part of the sequence.
        verify_png(directory / name, size)


def launch_with_plan(binary, output, arguments, timeout, plan):
    directory = output / "siv8-capture"
    config = directory / "plan.json"
    status = 0
    try:
        directory.mkdir()
        try:
            config.write_text(json.dumps(plan), encoding="utf-8")
            status = launch(binary, output, arguments, timeout)
        finally:
            # Normally consumed before Main(). Also clean up after a failed or interrupted launch.
            config.unlink(missing_ok=True)
            if status in (124, 130) and plan.get("record", {}).get("format") == "mp4":
                (directory / "recording.tmp.mp4").unlink(missing_ok=True)
        if status:
            return status
        verify_result(directory, plan)
    except (OSError, ValueError) as error:
        print(f"Frame run failed: {error}. See {output / 'run.log'}", file=sys.stderr)
        return status or 1
    print(f"Completed {plan['frames']} frames. Result: {directory / 'result.json'}")
    if "record" in plan:
        recording = plan["record"]
        path = directory / "recording.mp4" if recording["format"] == "mp4" else directory
        print(f"Recorded {recording['count']} frames at {plan['fixedFPS']} fps: {path}")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     epilog="Pass arguments to the app after --.")
    parser.add_argument("source", type=Path, help="C++ source or Markdown file")
    parser.add_argument("--program", type=int, help="1-based index in a multi-program document")
    parser.add_argument("--output", type=Path, help="new or empty output directory (default: unique temp)")
    parser.add_argument("--build-only", action="store_true", help="create the app without launching")
    parser.add_argument("--timeout", type=float, help="runtime limit in seconds, excluding the build")
    parser.add_argument("--frames", metavar="N", help="exit after N total completed frames (N >= 1)")
    parser.add_argument("--capture", metavar="I,J,...",
                        help="save zero-based frames as PNGs in siv8-capture/. "
                             "Without --frames, exit after the last capture or recorded frame")
    parser.add_argument("--record", metavar="DURATION",
                        help="record seconds (e.g. 1.5s, rounded up to whole frames) or frames (e.g. 90f)")
    parser.add_argument("--format", choices=("mp4", "png"), dest="record_format",
                        help="save --record as recording.mp4 (default) or a sequence of PNGs")
    parser.add_argument("--start-frame", metavar="S",
                        help="start --record at zero-based frame S, running all preceding frames (default: 0)")
    parser.add_argument("--fixed-fps", metavar="F",
                        help="advance app time by 1/F seconds per frame after frame 0 "
                             "(positive integer, default 60 for --record)")
    parser.add_argument("--no-pch", action="store_true", help="compile without a precompiled header")
    parser.add_argument("--reuse-engine", action="store_true",
                        help="reuse a previous engine build without checking for engine changes")
    argv = sys.argv[1:]
    split = argv.index("--") if "--" in argv else len(argv)
    args = parser.parse_args(argv[:split])
    forwarded = argv[split + 1:]
    if sys.platform != "darwin" or platform.machine() != "arm64":
        parser.error("This runner currently requires macOS on Apple Silicon.")
    if args.timeout is not None and not (math.isfinite(args.timeout) and args.timeout > 0):
        parser.error("--timeout must be a positive, finite number")
    try:
        plan = frame_plan(args.frames, args.fixed_fps, args.capture, record=args.record,
                          record_format=args.record_format, start_frame=args.start_frame)
        if args.build_only and (args.timeout is not None or forwarded or plan is not None):
            parser.error("App arguments, --timeout and frame options require a launch.")
        program = select_program(args.source, args.program)
        output = output_directory(args.output)
        print(f"Source: {program.label}\nOutput: {output}", flush=True)
        binary = build(program, output, not args.no_pch, args.reuse_engine, plan)
        if args.build_only:
            return 0
        if plan is not None:
            return launch_with_plan(binary, output, forwarded, args.timeout, plan)
        return launch(binary, output, forwarded, args.timeout)
    except KeyboardInterrupt:
        return 130
    except BuildError as error:
        print(error, file=sys.stderr)
        return 1
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    sys.exit(main())
