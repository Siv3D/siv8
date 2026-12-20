#!/usr/bin/env python3
"""Fetch verified fonts and render the game font guide with the current siv8 checkout."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
from urllib.parse import unquote


HERE = Path(__file__).resolve().parent
APP_DEV = HERE.parents[2] / "app-dev"
GALLERY = APP_DEV / "guides/game-fonts"
DEFAULT_CACHE = Path(tempfile.gettempdir()) / "siv8-game-fonts"


def verify_file(path, url, expected, offline):
    cached = path.is_file()
    if cached:
        data = path.read_bytes()
    elif offline:
        raise FileNotFoundError(f"Missing cached file: {path}")
    else:
        data = subprocess.check_output([
            "curl", "--disable", "--fail", "--silent", "--show-error", "--globoff",
            "--max-time", "45", "--retry", "2", url,
        ])

    actual = hashlib.sha256(data).hexdigest()
    if actual != expected:
        source = path if cached else url
        raise ValueError(f"SHA-256 mismatch for {source}\nExpected {expected}\nReceived {actual}")
    if not cached:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    return not cached


def prepare_fonts(cache, offline):
    sheets = json.loads((HERE / "fonts.json").read_text(encoding="utf-8"))
    files = {}
    for sheet, rows in sheets.items():
        if not re.fullmatch(r"[a-z0-9-]+", sheet) or not rows:
            raise ValueError(f"Invalid sheet: {sheet}")
        for row in rows:
            family = row["family"]
            if not re.fullmatch(r"[a-z0-9-]+", family):
                raise ValueError(f"Invalid family: {family}")
            # Several weights of a family share one OFL.txt.
            for key, digest in (("font", "sha256"), ("license", "license_sha256")):
                url = row[key]
                if not re.fullmatch(r"https://raw\.githubusercontent\.com/[^/]+/[^/]+/[0-9a-f]{40}/.+", url):
                    raise ValueError(f"Expected a pinned GitHub URL: {url}")
                filename = unquote(url.rsplit("/", 1)[1])
                if not re.fullmatch(r"[\w.,\[\]-]+\.ttf" if key == "font" else r"OFL\.txt", filename):
                    raise ValueError(f"Unexpected file name: {filename}")
                path = cache / family / filename
                spec = (url, row[digest])
                if files.setdefault(path, spec) != spec:
                    raise ValueError(f"Conflicting sources for {path}")
                if key == "font":
                    row["path"] = path.as_posix()

    def fetch(path):
        return verify_file(path, *files[path], offline)

    with ThreadPoolExecutor(max_workers=5) as pool:
        downloaded = sum(pool.map(fetch, files))
    print(f"Verified {len(files)} files ({downloaded} downloaded) in {cache}", flush=True)
    return sheets


def render(sheets, work):
    # The first frame uses only the engine's own typefaces.
    pages = work / "pages.json"
    entries = [[{"name": row["name"], "path": row["path"], "style": row.get("style", "")}
                for row in sheet] for sheet in sheets.values()]
    pages.write_text(json.dumps(entries), encoding="utf-8")
    names = ["bundled", *sheets]
    frames = ",".join(map(str, range(len(names))))
    build = work / "build"
    subprocess.run([
        sys.executable, APP_DEV / "run.py", HERE / "Main.cpp", "--output", build,
        "--fixed-fps", "60", "--capture", frames, "--timeout", "60", "--", pages,
    ], check=True)
    captures = build / "siv8-capture"
    result = json.loads((captures / "result.json").read_text(encoding="utf-8-sig"))
    images = {}
    for name, frame in zip(names, result["captures"]):
        rows = 3 if name == "bundled" else len(sheets[name])
        if (frame["width"], frame["height"]) != (1440, 154 * rows):
            raise ValueError(f"Unexpected dimensions for {name}: {frame}")
        images[name + ".png"] = captures / frame["file"]
    if len(images) != len(names):
        raise ValueError("Incomplete set of captures")
    return images


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache-dir", type=Path, default=DEFAULT_CACHE, help="external TTF and OFL cache")
    parser.add_argument("--offline", action="store_true", help="require every file in the cache")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--fetch-only", action="store_true", help="verify the cache without building")
    mode.add_argument("--check", action="store_true", help="fail if any PNG differs from the guide")
    mode.add_argument("--output", type=Path, help="write PNGs to this directory (default: new temp directory)")
    mode.add_argument("--update", action="store_true", help="replace the guide PNGs after rendering all sheets")
    args = parser.parse_args()

    sheets = prepare_fonts(args.cache_dir.resolve(), args.offline)
    if args.fetch_only:
        return 0

    # Keep the runner's build.log and run.log available if rendering fails.
    work = Path(tempfile.mkdtemp(prefix="siv8-font-render-"))
    images = render(sheets, work)
    changed = [name for name, path in images.items()
               if not (GALLERY / name).is_file() or path.read_bytes() != (GALLERY / name).read_bytes()]
    if changed:
        print("Different or missing: " + ", ".join(changed))
    else:
        print(f"All {len(images)} PNGs match the guide byte for byte.")

    if not args.check or changed:
        output = GALLERY if args.update else args.output
        if output is None:
            output = Path(tempfile.mkdtemp(prefix="siv8-font-png-"))
        output.mkdir(parents=True, exist_ok=True)
        for name in changed if args.update else images:
            shutil.copyfile(images[name], output / name)
        print(f"Images: {output.resolve()}")
    shutil.rmtree(work)
    return int(args.check and bool(changed))


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
