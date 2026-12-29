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


def prepare_fonts(cache, offline, manifest, names):
    sheets = json.loads(manifest.read_text(encoding="utf-8"))
    if names:
        # Resolve the whole request before starting any downloads.
        faces = {row["name"]: row for rows in sheets.values() for row in rows}
        missing = set(names) - faces.keys()
        if missing:
            raise ValueError(f"Unknown face in {manifest.name}: {', '.join(sorted(missing))}")
        sheets = {"selected": [faces[name] for name in dict.fromkeys(names)]}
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
    if names:
        for path in files:
            print(path)
    return sheets


def capture(work, source, data, heights, scenes):
    data["scenes"] = [{"name": name, "height": h} for name, h in scenes.items()]
    heights = {**heights, **scenes}
    pages = work / "pages.json"
    pages.write_text(json.dumps(data), encoding="utf-8")
    frames = ",".join(map(str, range(len(heights))))
    build = work / "build"
    subprocess.run([
        sys.executable, APP_DEV / "run.py", HERE / source, "--output", build,
        "--fixed-fps", "60", "--capture", frames, "--timeout", "180", "--", pages,
    ], check=True)
    captures = build / "siv8-capture"
    result = json.loads((captures / "result.json").read_text(encoding="utf-8-sig"))
    if len(result["captures"]) != len(heights):
        raise ValueError("Incomplete set of captures")
    images = {}
    for i, (name, height) in enumerate(heights.items()):
        frame = result["captures"][i]
        if (frame["frame"], frame["width"], frame["height"]) != (i, 1440, height):
            raise ValueError(f"Unexpected capture for {name}: {frame}")
        images[name + ".png"] = captures / frame["file"]
    return images


def render(sheets, work):
    entries = [[{"name": row["name"], "path": row["path"], "style": row.get("style", "")}
                for row in sheet] for sheet in sheets.values()]
    heights = {"bundled": 154 * 3}
    heights.update({key: 154 * len(rows) for key, rows in sheets.items()})
    scenes = {"rhythm": 560, "rally": 560, "dive": 560, "storybook": 560}
    return capture(work, "Main.cpp", {"pages": entries}, heights, scenes)


def jis_kanji(start, end, expected):
    # JIS X 0208 ku-ten, omitting the unassigned cells at the end of each level.
    text = "".join(bytes((ku + 0xA0, ten + 0xA0)).decode("euc_jp", errors="ignore")
                   for ku in range(start, end + 1) for ten in range(1, 95))
    if len(text) != expected or len(set(text)) != expected:
        raise ValueError(f"Unexpected JIS X 0208 mapping in rows {start}..{end}")
    return text


def coverage_table(sheets, report):
    def github(url):
        return url.replace("raw.githubusercontent.com/google/fonts/", "github.com/google/fonts/blob/")

    lines = [
        "# 日本語書体の収録文字と縦書き",
        "",
        "[場面と用途から選ぶ](../japanese-game-fonts.md) ・ [測定と再生成](../../../tools/preview/game-fonts/README.md#日本語の見本と検証表)",
        "",
        "書体名から見本に使った TTF、OFL から同じ版の著作権表示とライセンスを開けます。容量は TTF 単体です。",
        "標準書体の欄には `Typeface` の指定を示します。各表は見本の上から順に並んでいます。",
        "",
        "- 第1・第2は JIS X 0208 の各水準で主書体にある文字数です。追加の7字「霙霆鬪髙﨑𠮷＋」は欠ける字だけを記載しました。",
        "- 縦送りは縦用のメトリクスの有無、同一番号は `「」、。ー…ぇょっ` のうち縦でも字形番号が変わらない文字です。",
        "- 縦の「…」は縦組みで選ばれた輪郭の縦横比です。番号が変わっても点が横に並ぶ例は [M PLUS Rounded 1c](m-plus-rounded-1c.png) で確認できます。",
    ]
    headings = {"bundled": "標準書体", "line-seed-jp": "LINE Seed JP", "literature": "物語と明朝",
                "brush": "筆と古書", "letters": "手紙と日記", "round": "丸みと遊び",
                "m-plus-rounded-1c": "M PLUS Rounded 1c", "action": "漫画と勝負", "digital": "端末と看板"}
    bundled = ["Regular", "Bold", "Black", "CJK_Regular_JP"]
    if len(report) != len(bundled) + sum(map(len, sheets.values())):
        raise ValueError("Incomplete font measurements")
    rows = iter(report)
    for key, group in {"bundled": bundled, **sheets}.items():
        lines.extend(["", f"## {headings[key]}", "", f"[原寸見本]({key}.png)", "",
                      "| 書体 | " + ("Typeface" if key == "bundled" else "MiB / 配布条件") +
                      " | 第1 / 2965 | 第2 / 3390 | 追加7字の欠字 | 縦送り | 縦の「…」 | 同一番号 |",
                      "|---|---|---:|---:|---|---|---|---|"])
        for src in group:
            m = next(rows)
            name = m["name"]
            if key == "bundled":
                source = f"`{src}`"
                if src == "CJK_Regular_JP" and m["face"] != "NotoSansCJKjp-Medium":
                    raise ValueError(f"Unexpected JP face: {m['face']}")
            else:
                path = Path(src["path"])
                if name != src["name"] or m["face"] != src.get("postscript", path.stem):
                    raise ValueError(f"Unexpected face for {path}: {m['face']}")
                name = f"[{name}]({github(src['font'])})"
                source = f"{path.stat().st_size / (1024 ** 2):.2f} [OFL]({github(src['license'])})"
            lines.append(f"| {name} | {source} | {m['first']} | {m['second']} | {m['missing'] or 'なし'} | "
                         f"{'あり' if m['vertical'] else 'なし'} | {'縦長' if m['verticalDots'] else '横長'} | "
                         f"{m['unchanged'] or 'なし'} |")
    return "\n".join(lines) + "\n"


def render_japanese(sheets, work):
    scenes = {"cafe": 800, "combat": 540, "fallback": 172, "departures": 384,
              "whale": 560, "chalkboard": 560, "bakery": 560, "messages": 560}
    data = {"first": jis_kanji(16, 47, 2965), "second": jis_kanji(48, 84, 3390),
            "pages": list(sheets.values())}
    heights = {"bundled": 288 * 4}
    heights.update({key: 288 * len(rows) for key, rows in sheets.items()})
    outputs = capture(work, "Japanese.cpp", data, heights, scenes)
    report = json.loads((work / "build/coverage.json").read_text(encoding="utf-8-sig"))
    table = work / "coverage.md"
    table.write_bytes(coverage_table(sheets, report).encode("utf-8"))
    outputs[table.name] = table
    return outputs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--japanese", action="store_true", help="render Japanese specimens and coverage")
    parser.add_argument("--cache-dir", type=Path, default=DEFAULT_CACHE, help="external TTF and OFL cache")
    parser.add_argument("--offline", action="store_true", help="only use cached files")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--fetch-only", nargs="*", metavar="NAME",
                      help="fetch and verify the named faces and licenses, or all if omitted, without building")
    mode.add_argument("--check", action="store_true", help="fail if any output differs from the guide")
    mode.add_argument("--output", type=Path, help="write results to this directory (default: new temp directory)")
    mode.add_argument("--update", action="store_true", help="replace the guide files after rendering all sheets")
    args = parser.parse_args()

    gallery = APP_DEV / "guides" / ("japanese-game-fonts" if args.japanese else "game-fonts")
    manifest = HERE / ("japanese.json" if args.japanese else "fonts.json")
    sheets = prepare_fonts(args.cache_dir.resolve(), args.offline, manifest, args.fetch_only)
    if args.fetch_only is not None:
        return 0

    # Keep the runner's build.log and run.log available if rendering fails.
    work = Path(tempfile.mkdtemp(prefix="siv8-font-render-"))
    outputs = (render_japanese if args.japanese else render)(sheets, work)
    changed = [name for name, path in outputs.items()
               if not (gallery / name).is_file() or path.read_bytes() != (gallery / name).read_bytes()]
    if changed:
        print("Different or missing: " + ", ".join(changed))
    else:
        print(f"All {len(outputs)} files match the guide byte for byte.")

    if not args.check or changed:
        output = gallery if args.update else args.output
        if output is None:
            output = Path(tempfile.mkdtemp(prefix="siv8-font-png-"))
        output.mkdir(parents=True, exist_ok=True)
        for name in changed if args.update else outputs:
            shutil.copyfile(outputs[name], output / name)
        print(f"Results: {output.resolve()}")
    shutil.rmtree(work)
    return int(args.check and bool(changed))


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
