#!/usr/bin/env python3
"""Check local Markdown links and each guide area's own index.

Intentionally small: no network requests, heading-fragment validation, or
third-party dependencies. Check repository-owned prose, not fenced examples.
"""

import argparse
import os
from pathlib import Path
import re
import tempfile
from urllib.parse import unquote, urlsplit


INDEXED_AREAS = ("app-dev", "docs", "tools")
INLINE_LINK = re.compile(
    r"!?\[[^\]\n]*\]\(\s*(?:<([^>\n]+)>|([^\s)]+))"
    r"(?:\s+[\"'][^\"']*[\"'])?\s*\)"
)
REFERENCE = re.compile(r"^ {0,3}\[[^\]\n]+\]:\s*(?:<([^>\n]+)>|(\S+))")
FENCE = re.compile(r"^ {0,3}(`{3,}|~{3,})")


def destinations(text):
    """Yield (line number, destination) for inline links and reference definitions."""
    fence = None
    for number, line in enumerate(text.splitlines(), 1):
        marker = FENCE.match(line)
        if fence:
            if marker and marker[1][0] == fence[0] and len(marker[1]) >= len(fence):
                if not line[marker.end():].strip():
                    fence = None
            continue
        if marker:
            fence = marker[1]
            continue
        line = re.sub(r"(`+).*?\1", "", line)
        matches = list(INLINE_LINK.finditer(line))
        reference = REFERENCE.match(line)
        if reference:
            matches.append(reference)
        for match in matches:
            yield number, match[1] or match[2]


def check_index(root, area, graph):
    """A link from another area cannot substitute for a local route."""
    start = area / "README.md"
    index = start.relative_to(root)
    if start not in graph:
        return [f"{index}: missing documentation entry point"]
    unseen = {path for path in graph if path.is_relative_to(area)}
    pending = [start]
    while pending:
        source = pending.pop()
        if source in unseen:
            unseen.remove(source)
            pending.extend(graph[source] & unseen)
    return [f"{path.relative_to(root)}: not reachable from {index}" for path in sorted(unseen)]


def check(root):
    root = root.resolve()
    documents = set(root.glob("*.md"))
    for directory in (*INDEXED_AREAS, "Test/Manual", ".agents/skills"):
        for folder, subdirs, files in os.walk(root / directory):
            if "node_modules" in subdirs:
                subdirs.remove("node_modules")
            documents.update(Path(folder) / name for name in files if name.endswith(".md"))
    documents = {path.resolve() for path in documents}
    errors = []
    graph = {path: set() for path in documents}
    for source in sorted(documents):
        for number, href in destinations(source.read_text(encoding="utf-8-sig")):
            url = urlsplit(href)
            if url.scheme or url.netloc or not url.path:
                continue
            path = unquote(url.path)
            target = ((root / path.lstrip("/")) if path.startswith("/")
                      else (source.parent / path)).resolve()
            if not target.is_relative_to(root) or not target.exists():
                errors.append(f"{source.relative_to(root)}:{number}: missing local destination: {href}")
            elif target in graph:
                graph[source].add(target)
    for name in INDEXED_AREAS:
        errors.extend(check_index(root, root / name, graph))
    return errors


def self_test():
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        for name in INDEXED_AREAS:
            (root / name).mkdir()
            (root / name / "README.md").write_text(f"# {name}\n")
        (root / "docs" / "topic").mkdir()
        (root / "Test" / "Manual").mkdir(parents=True)
        index = root / "docs" / "README.md"
        index.write_text('[Topic](topic/README.md)\n[Rules](AGENTS.md)\n')
        (root / "docs" / "AGENTS.md").write_text("Rules\n")
        topic = root / "docs" / "topic" / "README.md"
        topic.write_text('[Details](<a note.md>#section)\n[encoded](a%20note.md "title")\n')
        (topic.parent / "a note.md").write_text(
            "# Notes\n```md\n[not a link](missing.md)\n```\n"
            "~~~\n[example](missing.md)\n~~~\n`[code](missing.md)`\n"
            "[web](https://example.invalid/no-network)\n[local heading](#heading)\n"
            "[ref]: ../README.md\n"
        )
        assert check(root) == [], check(root)
        app = root / "app-dev" / "README.md"
        package = app.parent / "samples" / "game" / "worker" / "node_modules" / "example"
        package.mkdir(parents=True)
        (package / "README.md").write_text("[External package](missing.md)\n")
        app.write_text("[Tools](../tools/README.md)\n")
        (root / "tools" / "README.md").write_text("[Example](../app-dev/example.md)\n")
        (root / "app-dev" / "example.md").write_text("[Back](README.md)\n")
        assert check(root) == [
            f"{Path('app-dev/example.md')}: not reachable from {Path('app-dev/README.md')}"
        ]
        app.write_text("[Example](example.md)\n")
        assert check(root) == [], check(root)
        skill = root / ".agents" / "skills" / "sample" / "SKILL.md"
        skill.parent.mkdir(parents=True)
        skill.write_text("[Guide](../../../app-dev/absent.md)\n")
        assert any("SKILL.md:1" in error for error in check(root))
        skill.write_text("[Guide](../../../app-dev/README.md)\n")
        assert check(root) == [], check(root)
        topic.write_text(topic.read_text() + "[missing](absent.md)\n")
        assert any("missing local destination" in error for error in check(root))
        topic.write_text("# Topic\n")
        assert any("a note.md: not reachable" in error for error in check(root))
        (root / "Test" / "Manual" / "Check.md").write_text("[bad](missing.md)\n")
        assert any(f"{Path('Test/Manual/Check.md')}:1" in error for error in check(root))
        topic.write_text("[escape](../../../outside.md)\n")
        assert any("outside.md" in error for error in check(root))
        index.unlink()
        assert any("missing documentation entry point" in error for error in check(root))
    print("Documentation checker self-tests passed.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return 0
    errors = check(Path(__file__).resolve().parents[1])
    if errors:
        print("\n".join(errors))
        return 1
    print("Documentation file links and index reachability OK.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
