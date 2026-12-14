#!/usr/bin/env python3
"""Build and launch a standalone siv8 C++ source or a manual program on macOS."""

from __future__ import annotations

import argparse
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
import subprocess
import sys
import tempfile
from time import perf_counter, sleep

import check


MAC = check.ROOT / "macOS"
PROJECT = MAC / "OpenSiv3D.xcodeproj"
APP_NAME = "Siv3D-Sample"
MIN_OS = "14.6"


class BuildError(Exception):
    def __init__(self, message, diagnostics=""):
        super().__init__(message)
        self.diagnostics = diagnostics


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


def build(program, output, use_pch, reuse_engine):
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
        obj = compile_program(program, work, log, use_pch)
        try:
            libraries, shaders = project_inputs(products)
        except (StopIteration, KeyError) as error:
            raise BuildError(f"Cannot read the Siv3D-Test link and Metal inputs from {PROJECT}") from error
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
                if not ready.is_file() or any(not lib.is_file() for lib in libraries
                                              if isinstance(lib, Path) and lib.parent == products):
                    raise BuildError("No complete engine build. Run once without --reuse-engine.")
            else:
                ready.unlink(missing_ok=True)
                build_step(log, "Engine", [
                    "xcodebuild", "-quiet", "-project", PROJECT, "-scheme", "Siv3D",
                    "-configuration", "Release", "-destination", "platform=macOS,arch=arm64",
                    "-derivedDataPath", cache / "DerivedData", f"CONFIGURATION_BUILD_DIR={products}",
                    "CODE_SIGNING_ALLOWED=NO", "build"])
                ready.touch()
            build_step(log, "Link", [
                "xcrun", "--sdk", "macosx", "clang++", f"-mmacosx-version-min={MIN_OS}",
                obj, *libraries, "-lobjc", "-Wl,-dead_strip",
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="C++ source or Markdown file")
    parser.add_argument("--program", type=int, help="1-based index in a multi-program document")
    parser.add_argument("--output", type=Path, help="new or empty output directory (default: unique temp)")
    parser.add_argument("--build-only", action="store_true", help="create the app without launching")
    parser.add_argument("--timeout", type=float, help="runtime limit in seconds, excluding the build")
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
    if args.build_only and (args.timeout is not None or forwarded):
        parser.error("App arguments and --timeout require a launch.")
    try:
        program = select_program(args.source, args.program)
        output = output_directory(args.output)
        print(f"Source: {program.label}\nOutput: {output}", flush=True)
        binary = build(program, output, not args.no_pch, args.reuse_engine)
        if args.build_only:
            return 0
        return launch(binary, output, forwarded, args.timeout)
    except BuildError as error:
        print(error, file=sys.stderr)
        return 1
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    sys.exit(main())
