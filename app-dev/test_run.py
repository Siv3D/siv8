#!/usr/bin/env python3
"""Integration checks for run.py. Requires a macOS desktop and the Metal toolchain."""

from pathlib import Path
import platform
import struct
import subprocess
import sys
import tempfile
import unittest


RUNNER = Path(__file__).resolve().with_name("run.py")
ASSETS = RUNNER.parents[1] / "macOS" / "App"
APP = "Siv3D-Sample.app"
FIRST = "```cpp\n#include <Siv3D.hpp>\nvoid Main() { missing_symbol(); }\n```\n"


@unittest.skipUnless(sys.platform == "darwin" and platform.machine() == "arm64", "Apple Silicon")
class RunnerTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name).resolve() / "作例 テスト"
        self.root.mkdir()
        self.output = self.root / "実行 結果"

    def invoke(self, source, *args, expected=0):
        result = subprocess.run([sys.executable, RUNNER, source, "--output", self.output, *args],
                                cwd=self.root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        output = result.stdout.decode("utf-8")
        self.assertEqual(result.returncode, expected, output)
        return output

    def test_inputs_and_existing_output(self):
        doc = "作例.md"
        (self.root / doc).write_text(FIRST + "```cpp windows\nvoid Main() {}\n```\n")
        choices = self.invoke(doc, expected=2)
        self.assertIn("--program 1  作例.md:2", choices)
        self.assertIn("--program 2  作例.md:6", choices)
        self.assertIn("windows only", self.invoke(doc, "--program", "2", expected=2))
        self.assertIn("Choose one program", self.invoke(doc, "--program", "0", expected=2))
        for timeout in ["0", "nan"]:
            summary = self.invoke(doc, "--program", "1", "--timeout", timeout, expected=2)
            self.assertIn("positive, finite", summary)
        summary = self.invoke(doc, "--program", "1", "--build-only", "--", "arg", expected=2)
        self.assertIn("require a launch", summary)
        self.assertFalse(self.output.exists())
        self.output.mkdir()
        log = self.output / "build.log"
        log.write_bytes(b"keep")
        self.assertIn("not empty", self.invoke(doc, "--program", "1", expected=2))
        self.assertEqual(log.read_bytes(), b"keep")

    def test_original_diagnostics_before_engine_build(self):
        (self.root / "作例.md").write_text(FIRST)
        summary = self.invoke("作例.md", "--build-only", expected=1)
        self.assertIn("作例.md:3:", summary)
        self.assertIn("missing_symbol", summary)
        log = (self.output / "build.log").read_text()
        self.assertIn("missing_symbol", log)
        self.assertNotIn("xcodebuild", log)
        self.assertEqual(list(self.output.iterdir()), [self.output / "build.log"])

    def test_link_error(self):
        (self.root / "Main.cpp").write_text("void Main() { extern void MissingRoutine(); MissingRoutine(); }")
        summary = self.invoke("Main.cpp", "--build-only", expected=1)
        self.assertIn("Link failed", summary)
        self.assertIn("MissingRoutine", summary)
        self.assertFalse((self.output / APP).exists())

    def test_build_only_then_timeout_with_reused_engine(self):
        (self.root / "Main.cpp").write_text(
            "#include <Siv3D.hpp>\nvoid Main() { while (System::Update()) {} }\n")
        self.output.mkdir()
        self.invoke("Main.cpp", "--build-only", "--no-pch")
        self.assertTrue((self.output / APP / "Contents/MacOS/Siv3D-Sample").is_file())
        self.assertFalse((self.output / "run.log").exists())
        self.output = self.root / "repeat"
        summary = self.invoke("Main.cpp", "--reuse-engine", "--timeout", "1", expected=124)
        self.assertIn("Timed out", summary)
        self.assertTrue((self.output / "run.log").is_file())
        self.assertNotIn("xcodebuild", (self.output / "build.log").read_text())

    def test_run_selected_markdown_program(self):
        (self.root / "local.hpp").write_text("constexpr int Width = 320;\n")
        source = self.root / "複数 作例.md"
        source.write_text(FIRST + """```c++ macos
# include <Siv3D.hpp>
# include "local.hpp"
# include <cstdio>

void Main()
{
    if (not System::GetCommandLineArgs().contains(U"青い 星")) { return; }
    const Texture picture{ U"example/windmill.png" };
    const Font font{ 20, Typeface::Heavy };
    if ((not picture) || (not font)) { return; }
    Scene::Configure(SceneConfig::Fixed({ Width, 240 }));
    if (System::Update())
    {
        picture.resized(Width, 240).draw();
        font(U"風車").draw(10, 10);
        ScreenCapture::SaveCurrentFrameTo(U"frame.png");
        if (System::Update())
        {
            std::puts("frame received");
            System::Exit(23);
        }
    }
}
```
""")
        original = source.read_bytes()
        self.invoke(source.name, "--program", "2", "--timeout", "15", "--", "青い 星", expected=23)
        self.assertEqual(source.read_bytes(), original)
        self.assertFalse((self.root / "Main.cpp").exists())
        self.assertIn("frame received", (self.output / "run.log").read_text())
        frame = (self.output / "frame.png").read_bytes()
        self.assertEqual(frame[:8], b"\x89PNG\r\n\x1a\n")
        self.assertEqual(struct.unpack(">II", frame[16:24]), (320, 240))
        example = self.output / "example/windmill.png"
        self.assertFalse(example.samefile(ASSETS / "example/windmill.png"))
        contents = self.output / APP / "Contents"
        self.assertTrue((contents / "Resources/default.metallib").is_file())
        self.assertTrue((contents / "Frameworks/dll/libpdfium.dylib").is_file())


if __name__ == "__main__":
    unittest.main()
