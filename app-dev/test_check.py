#!/usr/bin/env python3
"""Regression checks for check.py. The integration cases invoke the host compiler."""

import codecs
from concurrent.futures import ThreadPoolExecutor
from contextlib import redirect_stderr
import io
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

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

    @unittest.skipUnless(sys.platform == "win32", "MSVC cache identity")
    def test_msvc_toolchain_and_search_order(self):
        with tempfile.TemporaryDirectory() as folder, mock.patch.dict(os.environ, INCLUDE="a;b"):
            root = Path(folder)
            include = root / "include"
            include.mkdir()
            compiler = root / "cl.exe"
            compiler.touch()
            command = [str(compiler), "/MT"]
            key = check.cache_key(command, include)
            self.assertNotEqual(key, check.cache_key([str(compiler), "/MD"], include))
            for name, value in (("INCLUDE", "b;a"), ("WindowsSDKVersion", "other"),
                                ("VCToolsVersion", "other")):
                with mock.patch.dict(os.environ, {name: value}):
                    self.assertNotEqual(key, check.cache_key(command, include), name)
            (root / "c1xx.dll").touch()
            self.assertNotEqual(key, check.cache_key(command, include))

    def test_msvc_cache_diagnostics(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "missing.pch"
            for message in (b"file.cpp(1): fatal error C1853: incompatible",
                            b"cl : fatal error C2855: inconsistent options",
                            b"file.cpp(1): fatal error C1083: 'missing.pch'"):
                self.assertTrue(check.rejected_pch("windows", path, message))
            self.assertFalse(check.rejected_pch("windows", path, b"fatal error C1083: missing.hpp"))


class BatchTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        patch = mock.patch.object(check, "ROOT", Path(folder.name))
        patch.start()
        self.addCleanup(patch.stop)

    def write(self, name, text):
        path = check.ROOT / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
        return path

    def test_combined_batches(self):
        sample = self.write("app-dev/samples/Game/Main.cpp", "void Main() {}")
        self.write("app-dev/samples/Game/Helper.cpp", "int x;")
        self.write("app-dev/samples/Game/nested/Main.cpp", "void Main() {}")
        self.write("app-dev/guides/notes.md", "# Notes")
        guide = self.write("app-dev/guides/details/demo.md",
                           "```cpp\nint x;\n```\n```c++ windows\nvoid Main() {}\n```\n")
        manual = self.write("Test/Manual/demo.md", "```cpp\nvoid Main() {}\n```\n")
        programs = check.selected_programs([], ["samples", "guides", "manual", "samples"])
        self.assertEqual([(p.path, p.line, p.target) for p in programs],
                         [(sample, 0, ""), (guide, 5, "windows"), (manual, 2, "")])

    def test_empty_batch_and_malformed_guides(self):
        self.write("app-dev/samples/Game/Main.cpp", "void Main() {}")
        guide = self.write("app-dev/guides/notes.md", "```cpp\nint x;\n```\n")
        with self.assertRaisesRegex(ValueError, "--all-guides"):
            list(check.selected_programs([], ["samples", "guides"]))
        with self.assertRaisesRegex(ValueError, r"no fenced C\+\+"):
            list(check.selected_programs([guide], []))
        guide.write_bytes(b"```cpp\nvoid Main() {}\n")
        with self.assertRaisesRegex(ValueError, "unclosed"):
            list(check.selected_programs([], ["guides"]))

    def test_manual_stays_strict(self):
        self.write("Test/Manual/demo.md", "```cpp\nvoid Main() {}\n```\n```cpp\nint x;\n```\n")
        with self.assertRaisesRegex(ValueError, "demo.md:5"):
            list(check.selected_programs([], ["manual"]))


@unittest.skipUnless(sys.platform in ("darwin", "win32"), "requires a supported host")
class CompilerTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name) / "作例 PCH"
        self.root.mkdir()

    def invoke(self, *args, expected=0, env=None):
        result = subprocess.run([sys.executable, check.__file__, "--cache-dir", self.root,
                                 "-v", *args], cwd=self.root, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, env=env)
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
        self.invoke(expected=2)
        self.invoke("missing.cpp", expected=2)
        source = self.root / "empty.md"
        source.write_bytes(b"```cpp\nint x;\n```\n")
        self.assertIn("pass source paths", self.invoke("--all-samples", source, expected=2))
        self.assertIn("no fenced C++", self.invoke(source, expected=2))

    def test_main_and_macro_order(self):
        path = self.root / "Main.cpp"
        path.write_bytes(b"#define NO_S3D_USING\n#include <Siv3D.hpp>\nvoid Main() { s3d::Circle{}; }\n")
        self.assertIn("(plain,", self.invoke(path))
        path.write_bytes(b"void Main() { s3d::Circle{}; }\n")
        self.invoke(path, expected=1)

    def test_engine_option_scope(self):
        path = self.root / "Main.cpp"
        header = b"#include <Siv3D/EngineOption.hpp>\n"
        driver = b"SIV3D_SET(s3d::EngineOption::D3D11Driver::WARP);"
        pacing = b"SIV3D_SET(s3d::EngineOption::FramePacing::LowLatency);"
        # Keep the declarations on one line to catch generated name collisions.
        path.write_bytes(header + driver + b" " + pacing + b"\nvoid Main() {}\n")
        self.invoke(path)
        path.write_bytes(header + b"void Main() { " + pacing + b" }\n")
        self.invoke(path, expected=1)
        path.write_bytes(header + b"struct Settings { " + pacing + b" };\n")
        self.invoke(path, expected=1)

    def test_cache_hit_rejection_and_fallback(self):
        path = self.root / "Main.cpp"
        code = b"#include <Siv3D.hpp>\nvoid Main() { Circle{ 20 }.draw(); }\n"
        path.write_bytes(codecs.BOM_UTF8 + code)
        self.assertIn("PCH built", self.invoke(path))
        self.assertIn("PCH reused", self.invoke(path))
        cache, = self.root.glob("siv8-check-*/siv3d-*.pch")
        self.assertIn("PCH off", self.invoke("--no-pch", path))
        path.write_bytes(code + b"int32 error = missing_PCH_name;\n")
        output = self.invoke(path, expected=1)
        self.assertRegex(output, r"Main\.cpp(?::3:|\(3[,)]).*missing_PCH_name")
        self.assertTrue(cache.is_file())
        path.write_bytes(code)
        cache.write_bytes(b"invalid cache")
        self.assertIn("PCH rejected", self.invoke(path))
        self.assertFalse(cache.exists())
        self.assertIn("PCH unavailable", self.invoke("--cache-dir", path, path))
        self.assertEqual(path.read_bytes(), code)

    @unittest.skipUnless(sys.platform == "win32", "MSVC PCH")
    def test_concurrent_creation_and_markdown_locations(self):
        source = self.root / "two examples.md"
        (self.root / "local.hpp").write_bytes(b"constexpr int32 n = 42;\n")
        source.write_bytes(codecs.BOM_UTF8 + (
            "```cpp\r\n# include <Siv3D.hpp>\r\n#include \"local.hpp\"\r\n"
            "void Main() { static_assert(n == 42); }\r\n```\r\n"
            "```cpp\r\n\r\n  \r\n# include <Siv3D.hpp> // comment\r\n"
            "void Main() { missing_name(); }\r\n```\r\n").encode())
        # Both generation and use must ignore implicit compiler options.
        env = dict(os.environ, CL="/FImissing.h", _CL_="/P")
        with ThreadPoolExecutor(2) as pool:
            runs = [pool.submit(self.invoke, source, expected=1, env=env) for _ in range(2)]
            outputs = [run.result() for run in runs]
        self.assertEqual(sum("PCH built" in out for out in outputs), 1)
        self.assertEqual(sum("PCH reused" in out for out in outputs), 1)
        for out in outputs:
            self.assertIn(f"OK {source}:2 (PCH,", out)
            self.assertIn(f"FAIL {source}:7 (PCH,", out)
            self.assertRegex(out, rf"{re.escape(source.as_posix())}\(10\).*missing_name")
        cache, = self.root.glob("siv8-check-*/siv3d-*.pch")
        self.assertTrue(cache.is_file())
        for pattern in ("*.cpp", "*.obj", "*.exe", "*.i"):
            self.assertFalse(list(self.root.rglob(pattern)), pattern)

    @unittest.skipUnless(sys.platform == "win32", "MSVC PCH")
    def test_local_header_precedence(self):
        source = self.root / "local.md"
        source.write_bytes(b"```cpp\n#include <Siv3D.hpp>\nvoid Main() {}\n```\n")
        (self.root / "vector").write_bytes(b"#error local_vector_header\n")
        output = self.invoke(source, expected=1)
        self.assertIn("(plain,", output)
        self.assertIn("local_vector_header", output)

    @unittest.skipUnless(sys.platform == "win32", "MSVC PCH")
    def test_updated_header_replaces_cache(self):
        include = self.root / "include"
        include.mkdir()
        (include / "Siv3D.hpp").write_bytes(b'#include "value.hpp"\n')
        header = include / "value.hpp"
        header.write_bytes(b"constexpr int value = 1;\n")
        with mock.patch.object(check, "INCLUDE", include):
            command = check.compiler_command("windows")
            first, state = check.prepare_pch(command, self.root)
            self.assertEqual(state, "built")
            header.write_bytes(b"constexpr int value = 2;\n")
            second, state = check.prepare_pch(command, self.root)
            self.assertEqual(state, "built")
            self.assertNotEqual(first, second)
            self.assertFalse(first.exists())
            self.assertTrue(second.is_file())

    @unittest.skipUnless(sys.platform == "win32", "MSVC PCH")
    def test_compiler_errors_are_not_retried(self):
        path = self.root / "Main.cpp"
        program = check.Program(path, "#include <Siv3D.hpp>\nvoid Main() {}\n")
        path.write_bytes(program.source.encode())
        cache = self.root / "siv3d-test.pch"
        ice = b"fatal error C1001: internal error\n"
        result = subprocess.CompletedProcess([], 2, ice)
        with mock.patch.object(check, "cache_key", return_value="0" * 64), \
                mock.patch.object(subprocess, "run", return_value=result) as run, \
                redirect_stderr(io.StringIO()) as err:
            self.assertEqual(check.prepare_pch([sys.executable], self.root), (None, "failed"))
            self.assertIn("C1001", err.getvalue())
            run.assert_called_once()
        for message in (ice, b"fatal error C1083: missing local.hpp", b"error C2065: bad_name",
                        b"Main.cpp(3): fatal error C1189: #error: fatal error C1852: deliberate"):
            result = subprocess.CompletedProcess([], 2, message)
            with mock.patch.object(subprocess, "run", return_value=result) as run:
                checked, mode, _ = check.check_one(program, ["cl.exe"], "windows", cache, self.root)
                self.assertIs(checked, result)
                self.assertEqual(mode, "PCH")
                run.assert_called_once()


if __name__ == "__main__":
    if sys.platform == "win32":
        # Preserve the checker's UTF-8 diagnostics in piped failure reports.
        sys.stderr.reconfigure(encoding="utf-8", newline="\n")
    unittest.main()
