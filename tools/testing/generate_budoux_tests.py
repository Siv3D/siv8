#!/usr/bin/env python3
"""Generate Japanese phrase boundaries using an extracted BudouX source release."""

import argparse
import hashlib
import json
from pathlib import Path
import sys


VERSION = "0.11.0"
PARSER_SHA256 = "21c16e40792317da13b96f80d20187b9761d13c5d0d1427cb36bb973fb9e4042"
OUTPUT = Path(__file__).resolve().parents[2] / "Test/data/budoux/japanese.json"

# Preserve the original code points, including invisible characters and combining marks.
SAMPLES = (
    "", "あ", "あい", "A", "123", "　", "\u200b", "\u200b\u200b",
    "今日はいい天気ですね。", "明日は晴れです。", "この石は、勇者の証だ。", "（これを）", "これを…", "どうもッ", "その名はー",
    "扉を開くにはボタンを押してください。", "次は「森の入口」です。", "『虹のかけら』を３個手に入れた！",
    "今日はあっという間に日が暮れた。", "もう一度、会いたい。", "さあ、どこへ行こう？　海？　山？",
    "宿に泊まるとＨＰが５０回復します。", "あと1,200 Gで剣を買えます。", "現在の達成率は99.5%です。",
    "Siv3D v0.8でゲームを作ろう！", "画面サイズ：1,280×720 px", "https://example.org/で確認できます。",
    "次のステージは Stage 4-2 です。", "決定\tEnter　移動\t←↑↓→", "abc DEF 123", "こんにちは、世界！Hello!",
    "か\u3099んは\u3099ろう。", "がんばろう。", "今日はか\u3099んは\u3099るぞ。", "ｶﾞｲﾄﾞを開きますか？",
    "葛\U000e0100飾区に行こう。", "今日は☀\ufe0fです。", "今日は👩‍🚀と宇宙へ！", "家族👨‍👩‍👧‍👦でお出かけ。",
    "君に👍🏽を送ったよ。", "旗は🇯🇵🇨🇦🇫🇷です。", "今日は\u200d晴れです。", "これは\u200cテストです。",
    "今日は\u200b晴れです。", "\u200b\u200b今日は\u200b\u200b晴れです。\u200b", "この\u2060石は、勇者の証だ。",
    "\ufeff今日は晴れです。", "彼は\u0000ここにいる。", "明日だ\nはい、行こう。", "明日だ\r\nはい、行こう。",
    "今日は晴れです。\r\n\r\n明日も晴れる。\n", "続きは\u2028次の行。\u2029", "前\r後",
    "明日だ\ufffcはい、行こう。", "これは\ufffcです。\ufffc今日は晴れです。", "\ufffc\ufffcを押してください。",
)


def generate(source: Path) -> bytes:
    if not (source / "budoux/__init__.py").is_file():
        raise ValueError(f"Expected an extracted budoux-{VERSION} source directory at {source}")
    if hashlib.sha256((source / "budoux/parser.py").read_bytes()).hexdigest() != PARSER_SHA256:
        raise ValueError(f"Expected the original budoux-{VERSION} parser.py")
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(source.resolve()))
    import budoux

    if budoux.__version__ != VERSION:
        raise ValueError(f"Expected BudouX {VERSION}, found {budoux.__version__}")
    parser = budoux.load_default_japanese_parser()
    # Escape invisible separators so diffs show where the input changed.
    escapes = {ord(ch): json.dumps(ch)[1:-1] for ch in "\u200b\u200c\u200d\u2060\u2028\u2029\ufeff\ufffc"}
    rows = []
    for text in SAMPLES:
        example = {"text": text, "boundaries": parser.parse_boundaries(text)}
        rows.append("    " + json.dumps(example, ensure_ascii=False).translate(escapes))
    result = f'{{\n  "budoux": "{VERSION}",\n  "examples": [\n' + ",\n".join(rows) + "\n  ]\n}\n"
    return result.encode("utf-8")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path, help=f"directory extracted from budoux-{VERSION}.tar.gz")
    cli.add_argument("--check", action="store_true", help="verify the fixture without writing to it")
    args = cli.parse_args()
    try:
        data = generate(args.source)
        if OUTPUT.exists() and OUTPUT.read_bytes() == data:
            return
        if args.check:
            cli.error(f"Regeneration needed: {OUTPUT}")
        OUTPUT.parent.mkdir(parents=True, exist_ok=True)
        OUTPUT.write_bytes(data)
    except (OSError, ValueError, ImportError) as error:
        cli.error(str(error))


if __name__ == "__main__":
    main()
