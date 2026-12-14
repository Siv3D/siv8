#!/usr/bin/env python3
"""Regression checks for check.py. The integration cases invoke the host compiler."""

import codecs
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest

import check


class ParsingTests(unittest.TestCase):
    def test_independent_programs_and_fences(self):
        text = ("````md\n```cpp\nvoid Main() {}\n```\n````\n"
                "~~~c++ macos\nvoid Main() {}\n~~~\n"
                "```cpp\nint x;\n```\n"
                "```cpp\nvoid Main()\n{\n}\n```\n")
        programs = list(check.markdown_programs(Path("doc.md"), text))
        self.assertEqual([(p.line, p.target) for p in programs], [(7, "macos"), (13, "")])
        self.assertEqual(programs[1].source, "void Main()\n{\n}\n")
        with self.assertRaisesRegex(ValueError, "doc.md:10"):
            list(check.markdown_programs(Path("doc.md"), text, manual=True))
        with self.assertRaisesRegex(ValueError, "unclosed"):
            list(check.markdown_programs(Path("doc.md"), text.rstrip("`\n")))

    def test_only_precompile_the_leading_header(self):
        header = "# include <Siv3D.hpp>\n"
        self.assertTrue(check.PREFIX.match("\n#include <Siv3D.hpp> // v0.8\n"))
        for prefix in ("#define NO_S3D_USING\n", "#include <string>\n", "#if 0\n", "// "):
            self.assertFalse(check.PREFIX.match(prefix + header))

    def test_header_content_changes_the_key(self):
        with tempfile.TemporaryDirectory() as folder:
            include = Path(folder)
            header = include / "detail/sample.ipp"
            header.parent.mkdir()
            header.write_bytes(b"v1")
            key = check.cache_key([sys.executable], include)
            header.write_bytes(b"v2")
            self.assertNotEqual(key, check.cache_key([sys.executable], include))


@unittest.skipUnless(sys.platform in ("darwin", "win32"), "requires a supported host")
class CompilerTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name) / "作例 PCH"
        self.root.mkdir()

    def invoke(self, *args, expected=0):
        result = subprocess.run([sys.executable, check.__file__, "--cache-dir", self.root,
                                 "-v", *args], cwd=self.root, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
        output = result.stdout.decode("utf-8")
        self.assertEqual(result.returncode, expected, output)
        self.assertNotIn("\r\r\n", output)
        return output

    def test_original_lines_and_local_includes(self):
        (self.root / "local.hpp").write_bytes(b"constexpr int n = 42;\n")
        source = self.root / "two examples.md"
        source.write_bytes(codecs.BOM_UTF8 + (
            "```cpp\r\n#include \"local.hpp\"\r\nvoid Main() { static_assert(n == 42); }\r\n```\r\n"
            "```cpp\r\nvoid Main()\r\n{\r\n    missing_name();\r\n}\r\n```\r\n").encode())
        output = self.invoke(source, expected=1)
        self.assertIn("2 checked, 1 failed", output)
        self.assertRegex(output, rf"{re.escape(source.as_posix())}(?::8:|\(8[,)]).*missing_name")
        self.assertFalse(list(self.root.glob("*.obj")))
        self.assertFalse(list(self.root.glob("*.exe")))
        self.assertFalse((self.root / "Main.cpp").exists())

    def test_invalid_input(self):
        self.invoke("missing.cpp", expected=2)
        source = self.root / "empty.md"
        source.write_bytes(b"```cpp\nint x;\n```\n")
        self.assertIn("no fenced C++", self.invoke(source, expected=2))

    def test_main_and_macro_order(self):
        path = self.root / "Main.cpp"
        path.write_bytes(b"#define NO_S3D_USING\n#include <Siv3D.hpp>\nvoid Main() { s3d::Circle{}; }\n")
        self.assertIn("(plain,", self.invoke(path))
        path.write_bytes(b"void Main() { s3d::Circle{}; }\n")
        self.invoke(path, expected=1)

    @unittest.skipUnless(sys.platform == "darwin", "Clang PCH cache")
    def test_cache_hit_rejection_and_fallback(self):
        path = self.root / "Main.cpp"
        code = b"#include <Siv3D.hpp>\nvoid Main() { Circle{ 20 }.draw(); }\n"
        path.write_bytes(codecs.BOM_UTF8 + code)
        self.assertIn("PCH built", self.invoke(path))
        self.assertIn("PCH reused", self.invoke(path))
        cache, = self.root.glob("siv8-check-*/siv3d-*.pch")
        path.write_bytes(code + b"int error = missing_PCH_name;\n")
        self.assertIn("missing_PCH_name", self.invoke(path, expected=1))
        self.assertTrue(cache.is_file())
        path.write_bytes(code)
        cache.write_bytes(b"invalid cache")
        self.assertIn("PCH rejected", self.invoke(path))
        self.assertFalse(cache.exists())
        self.assertIn("PCH off", self.invoke("--no-pch", path))
        self.assertFalse(cache.exists())
        self.assertIn("PCH unavailable", self.invoke("--cache-dir", path, path))
        self.assertEqual(path.read_bytes(), code)


if __name__ == "__main__":
    if sys.platform == "win32":
        # Preserve the checker's UTF-8 diagnostics in piped failure reports.
        sys.stderr.reconfigure(encoding="utf-8", newline="\n")
    unittest.main()
