#!/usr/bin/env python3
"""Syntax-check standalone siv8 C++ sources or complete Main programs in Markdown."""

from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
from dataclasses import dataclass
import hashlib
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
import tempfile
from time import perf_counter, sleep


ROOT = Path(__file__).resolve().parents[1]
INCLUDE = ROOT / "Siv3D" / "include"
BATCHES = {
    "samples": "app-dev/samples/*/Main.cpp",
    "guides": "app-dev/guides/**/*.md",
    "manual": "Test/Manual/**/*.md",
}
FENCE = re.compile(r"^ {0,3}(`{3,}|~{3,})(.*)$")
MAIN = re.compile(r"^\s*void\s+Main\s*\(", re.MULTILINE)
# Never pre-include Siv3D ahead of a macro, a conditional or another header.
PREFIX = re.compile(r"\s*#[ \t]*include[ \t]*<Siv3D\.hpp>[ \t]*(?://[^\n]*)?(?:\n|$)")


@dataclass(frozen=True)
class Program:
    path: Path
    source: str
    line: int = 0
    target: str = ""

    @property
    def label(self):
        return f"{self.path}:{self.line}" if self.line else str(self.path)


def markdown_programs(path, text, *, manual=False):
    """Keep each fenced program independent, including repeated Main definitions."""
    lines = text.splitlines(keepends=True)
    marker = None
    for number, line in enumerate(lines, 1):
        match = FENCE.match(line)
        if not match:
            continue
        fence, info = match.groups()
        if marker is None:
            marker = fence
            start = number
            tags = info.lower().split()
        elif fence.startswith(marker) and not info.strip():
            marker = None
            if tags and tags[0] in ("cpp", "c++"):
                source = "".join(lines[start:number - 1])
                if not MAIN.search(source):
                    if manual:
                        raise ValueError(f"{path}:{start + 1}: expected void Main() in manual program")
                    continue
                target = tags[1] if len(tags) == 2 and tags[1] in ("macos", "windows") else ""
                yield Program(path, source, start + 1, target)
    if marker:
        raise ValueError(f"{path}:{start}: unclosed code fence")


def load_programs(path, *, manual=False, allow_empty=False):
    text = path.read_text(encoding="utf-8-sig")
    if path.suffix.lower() in (".cpp", ".cc", ".cxx"):
        return [Program(path, text)]
    if path.suffix.lower() == ".md":
        programs = list(markdown_programs(path, text, manual=manual))
        if programs or allow_empty:
            return programs
        raise ValueError(f"{path}: no fenced C++ program with void Main()")
    raise ValueError(f"{path}: expected a C++ source or Markdown file")


def selected_programs(files, batches):
    for path in files:
        yield from load_programs(path)
    for name in dict.fromkeys(batches):
        found = False
        for path in sorted(ROOT.glob(BATCHES[name])):
            # Guides may contain only prose or fragments. Manual checks must be runnable.
            programs = load_programs(path, manual=name == "manual", allow_empty=name == "guides")
            if programs:
                found = True
                yield from programs
        if not found:
            raise ValueError(f"--all-{name}: no programs found in {BATCHES[name]}")


def compiler_command(host):
    if host == "windows":
        compiler = shutil.which("cl.exe")
        if not compiler or os.environ.get("VSCMD_ARG_TGT_ARCH", "").lower() != "x64":
            raise ValueError("Run in the VS 2026 x64 Native Tools Command Prompt or x64 Developer PowerShell.")
        return [compiler, "/nologo", "/TP", "/std:c++latest", "/permissive-",
                "/EHsc", "/utf-8", "/Zc:__cplusplus", "/MT", "/DNDEBUG", "/D_WINDOWS",
                "/DUNICODE", "/D_UNICODE", "/D_ENABLE_EXTENDED_ALIGNED_STORAGE",
                "/D_SILENCE_CXX23_ALIGNED_STORAGE_DEPRECATION_WARNING",
                "/D_SILENCE_CXX23_DENORM_DEPRECATION_WARNING",
                f"/I{INCLUDE}", f"/I{INCLUDE / 'ThirdParty'}"]

    def xcrun(*args):
        return subprocess.check_output(["xcrun", "--sdk", "macosx", *args], text=True).strip()

    return [xcrun("--find", "clang++"), "-isysroot", xcrun("--show-sdk-path"),
            "-std=gnu++23", "-mmacosx-version-min=14.6", "-fpch-validate-input-files-content",
            "-I", str(INCLUDE), "-I", str(INCLUDE / "ThirdParty")]


def msvc_environment():
    # Implicit /FI, /P, etc. would affect both PCH creation and syntax checks.
    return {k: v for k, v in os.environ.items() if k.upper() not in ("CL", "_CL_")}


def msvc_include_dirs():
    return [Path(p.strip('"')).absolute() for p in os.environ.get("INCLUDE", "").split(";") if p]


def shadowing_directories(programs):
    # Markdown's extra /I precedes INCLUDE. A local "vector" or "sys" could
    # change what Siv3D.hpp itself sees. Keep those programs on the plain path.
    parents = {p.path.parent for p in programs if p.line and PREFIX.match(p.source)}
    if not parents:
        return set()
    try:
        system = {name.casefold() for path in msvc_include_dirs() if path.is_dir()
                  for name in os.listdir(path)}
        return {p for p in parents if any(name.casefold() in system for name in os.listdir(p))}
    except OSError:
        # Reading a source file need not grant permission to list its directory.
        return parents


def cache_key(command, include):
    def stamp(path):
        info = path.stat()
        return info.st_mtime_ns, info.st_size

    compiler = Path(command[0])
    identity = (command, platform.machine(), *stamp(compiler))
    if sys.platform == "win32":
        frontend = compiler.with_name("c1xx.dll")
        tools = ("VCToolsInstallDir", "VCToolsVersion", "WindowsSdkDir", "WindowsSDKVersion",
                 "UniversalCRTSdkDir", "UCRTVersion", "VSCMD_ARG_HOST_ARCH", "VSCMD_ARG_TGT_ARCH")
        identity += (stamp(frontend) if frontend.exists() else None, msvc_include_dirs(),
                     tuple(os.environ.get(k) for k in tools))
    else:
        identity += (os.environ.get("CPATH"), os.environ.get("CPLUS_INCLUDE_PATH"))
    # Timestamp checks can miss same-size edits in the same second.
    digest = hashlib.sha256(repr(identity).encode())
    for path in sorted(include.rglob("*")):
        if path.is_file():
            digest.update(os.fsencode(path.relative_to(include)) + b"\0")
            digest.update(hashlib.sha256(path.read_bytes()).digest())
    return digest.hexdigest()


def discard_cache(path):
    try:
        path.unlink(missing_ok=True)
    except OSError as error:
        print(f"Could not discard cached PCH: {error}", file=sys.stderr)


def decode_diagnostics(data):
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError:
        return data.decode("mbcs" if sys.platform == "win32" else "utf-8", "replace")


def write_diagnostics(data):
    sys.stderr.write(decode_diagnostics(data))
    sys.stderr.flush()


def msvc_pch_command(command, output):
    source = output.with_suffix(".cpp")
    source.write_bytes(b"#include <Siv3D.hpp>\n")
    return [*command, "/c", "/YcSiv3D.hpp", f"/Fp{output}", f"/Fo{output.with_suffix('.obj')}", source]


def build_msvc_pch(command, output):
    return subprocess.run(msvc_pch_command(command, output), stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, env=msvc_environment())


def build_clang_pch(command, output):
    # Avoid a dependency on a wrapper header. pcg_extras.hpp uses a timestamp.
    return subprocess.run(
        [*command, "-Wno-pch-date-time", "-x", "c++-header", "-", "-o", output],
        input=b"#include <Siv3D.hpp>\n", stdout=subprocess.PIPE, stderr=subprocess.STDOUT)


@contextmanager
def build_lock(directory):
    if sys.platform != "win32":
        yield
        return
    import msvcrt
    # Closing the file releases the byte-range lock, even if the process exits.
    with (directory / "build.lock").open("a+b") as lock:
        lock.seek(0)
        # LK_LOCK gives up after ten attempts. A cold PCH or engine build
        # can take longer. Wait only for contention, keeping Ctrl+C responsive.
        while True:
            try:
                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
                break
            except PermissionError:
                sleep(0.1)
        yield


def prepare_pch(command, cache_root):
    checkout = hashlib.sha256(os.fsencode(ROOT)).hexdigest()[:16]
    directory = cache_root / f"siv8-check-{checkout}"
    windows = sys.platform == "win32"
    build = build_msvc_pch if windows else build_clang_pch
    result = None
    try:
        directory.mkdir(parents=True, exist_ok=True, mode=0o700)
        path = directory / f"siv3d-{cache_key(command, INCLUDE)}.pch"
        if path.is_file():
            return path, "reused"
        with build_lock(directory):
            if path.is_file():
                return path, "reused"
            with tempfile.TemporaryDirectory(dir=directory) as temp:
                output = Path(temp) / "Siv3D.pch"
                result = build(command, output)
                if result.returncode:
                    write_diagnostics(result.stdout)
                    if windows:
                        return None, "failed"
                    print("PCH creation failed, checking without it.", file=sys.stderr)
                    return None, "unavailable"
                output.replace(path)
            for old in directory.glob("siv3d-*.pch"):
                if old != path and re.fullmatch(r"siv3d-[0-9a-f]{64}\.pch", old.name):
                    discard_cache(old)
        return path, "built"
    except OSError as error:
        # A cleanup error must not turn a compiler failure into a retry.
        if windows and result and result.returncode:
            print(error, file=sys.stderr)
            return None, "failed"
        print(f"PCH unavailable ({error}), checking without it.", file=sys.stderr)
        return None, "unavailable"


def rejected_pch(host, pch, diagnostics):
    if host == "windows":
        # Match the compiler's code, not e.g. the text of a user's #error.
        errors = re.findall(rb"(?:^|: )(?:fatal )?error (C\d+):([^\r\n]*)", diagnostics, re.MULTILINE)
        if len(errors) != 1:
            return False
        code, detail = errors[0]
        # Never retry C1001 or a missing source include (also C1083).
        return (code in (b"C1852", b"C1853", b"C2855")
                or (code == b"C1083" and pch.name.encode() in detail and not pch.exists()))
    return (os.fsencode(pch) in diagnostics
            or re.search(rb"^fatal error: .*?(PCH|precompiled header|AST file)",
                         diagnostics, re.MULTILINE))


def program_inputs(program, host, pch, temp):
    path = program.path.absolute()
    windows = host == "windows"
    flags = []
    if program.line:
        # Keep both the original location in diagnostics and local quoted includes.
        name = path.as_posix().replace("\\", "\\\\").replace('"', '\\"')
        flags += [f"/I{path.parent}"] if windows else ["-iquote", str(path.parent)]
        path = temp / "Main.cpp"
        source = program.source
        if windows and pch:
            # /Yu skips the initial #line. Count leading blank lines as well.
            match = PREFIX.match(program.source)
            prefix = match.group()
            next_line = program.line + prefix.count("\n")
            source = prefix + f'#line {next_line} "{name}"\n' + source[match.end():]
        path.write_bytes(f'#line {program.line} "{name}"\n{source}'.encode())
    return flags, path


def check_one(program, command, host, pch, temp):
    started = perf_counter()
    windows = host == "windows"
    if not PREFIX.match(program.source):
        pch = None
    includes, path = program_inputs(program, host, pch, temp)
    flags = [*command, "/Zs" if windows else "-fsyntax-only", *includes]
    env = msvc_environment() if windows else None

    def compile_source(cache):
        options = []
        if cache:
            options = ["/YuSiv3D.hpp", f"/Fp{cache}"] if windows else ["-include-pch", cache]
        return subprocess.run([*flags, *options, path], stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, env=env)

    result = compile_source(pch)
    mode = "PCH" if pch else "plain"
    if pch and result.returncode and rejected_pch(host, pch, result.stdout):
        # A damaged cache or a changed SDK must not make a valid program fail.
        result = compile_source(None)
        mode = "fallback"
    return result, mode, perf_counter() - started


def run(args):
    host = {"darwin": "macos", "win32": "windows"}.get(sys.platform)
    if not host:
        raise ValueError("Supported hosts are macOS and Windows.")
    programs = []
    skipped = 0
    for program in selected_programs(args.files, args.batches):
        if program.target and program.target != host:
            skipped += 1
            print(f"SKIP {program.label} ({program.target} only)")
        else:
            programs.append(program)
    if not programs:
        raise ValueError("No programs to check on this host.")

    started = perf_counter()
    command = compiler_command(host)
    pch = None
    state = "off"
    shadowed = set()
    if not args.no_pch:
        if host == "windows":
            shadowed = shadowing_directories(programs)
        if any(PREFIX.match(p.source) and not (p.line and p.path.parent in shadowed)
               for p in programs):
            pch, state = prepare_pch(command, args.cache_dir)
    if args.verbose:
        print(f"Compiler: {command[0]}\nPCH: {state} {pch or ''}", flush=True)
    if state == "failed":
        print("PCH creation failed.", file=sys.stderr)
        return 1

    def check(item):
        index, program = item
        folder = Path(workspace) / str(index)
        folder.mkdir()
        cache = None if program.line and program.path.parent in shadowed else pch
        return check_one(program, command, host, cache, folder)

    failed = 0
    with tempfile.TemporaryDirectory() as workspace, ThreadPoolExecutor(args.jobs) as pool:
        results = pool.map(check, enumerate(programs))
        for program, (result, mode, elapsed) in zip(programs, results):
            if result.returncode:
                failed += 1
            if mode == "fallback":
                state = "rejected"
            if args.verbose or result.returncode or mode == "fallback":
                status = "FAIL" if result.returncode else "OK"
                print(f"{status} {program.label} ({mode}, {elapsed:.2f}s)", flush=True)
            if result.stdout:
                write_diagnostics(result.stdout)
    if state == "rejected":
        discard_cache(pch)
    print(f"{len(programs)} checked, {failed} failed, {skipped} skipped "
          f"| PCH {state} | {perf_counter() - started:.2f}s")
    return int(failed != 0)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="*", type=Path, help="C++ sources or Markdown files")
    for name, pattern in BATCHES.items():
        parser.add_argument(f"--all-{name}", dest="batches", action="append_const", const=name,
                            default=[], help=f"check all programs in {pattern}")
    parser.add_argument("--no-pch", action="store_true", help="disable the precompiled header")
    parser.add_argument("--cache-dir", type=Path, default=Path(tempfile.gettempdir()),
                        help="parent of the per-checkout PCH cache (default: system temp)")
    parser.add_argument("-j", "--jobs", type=int, default=min(4, os.cpu_count() or 1),
                        help="maximum concurrent compiler processes (default: up to 4)")
    parser.add_argument("-v", "--verbose", action="store_true", help="show per-program times and paths")
    args = parser.parse_args()
    if bool(args.files) == bool(args.batches):
        parser.error("pass source paths or one or more of --all-samples, --all-guides, --all-manual")
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    try:
        return run(args)
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    if sys.platform == "win32":
        # Keep non-ASCII filenames intact when output is piped to another tool.
        sys.stdout.reconfigure(encoding="utf-8")
        # cl.exe already emits CRLF. Avoid adding a second carriage return.
        sys.stderr.reconfigure(encoding="utf-8", newline="\n")
    sys.exit(main())
