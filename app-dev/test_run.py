#!/usr/bin/env python3
"""Regression checks for run.py. Integration cases need a macOS desktop and the Metal toolchain."""

import json
from pathlib import Path
import platform
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

import run


RUNNER = Path(__file__).resolve().with_name("run.py")
ASSETS = RUNNER.parents[1] / "macOS" / "App"
APP = "Siv3D-Sample.app"
FIRST = "```cpp\n#include <Siv3D.hpp>\nvoid Main() { missing_symbol(); }\n```\n"


class FramePlanTests(unittest.TestCase):
    def test_normalization_and_limits(self):
        self.assertIsNone(run.frame_plan(None, None, None))
        self.assertEqual(run.frame_plan("1", None, None), {"version": 1, "frames": 1, "capture": []})
        self.assertEqual(run.frame_plan(None, "60", "76,60,0,60"),
                         {"version": 1, "frames": 77, "fixedFPS": 60, "capture": [0, 60, 76]})
        self.assertEqual(run.frame_plan("8", None, "0,1")["frames"], 8)
        self.assertEqual(run.frame_plan(None, "2147483647", "2147483646")["frames"], 2147483647)

    def test_old_engine_cache(self):
        with tempfile.TemporaryDirectory() as folder:
            products = Path(folder)
            ready = products / "engine.ready"
            ready.touch()  # Pre-automation runner marker
            library = products / "libSiv3D.a"
            library.touch()
            with self.assertRaisesRegex(run.BuildError, "without --reuse-engine"):
                run.check_engine_cache(ready, products, [library])
            ready.write_bytes(run.ENGINE_CACHE_VERSION)
            run.check_engine_cache(ready, products, [library])

    def test_cleanup_and_exit_priority_without_result(self):
        plan = run.frame_plan(None, None, "0")
        for status in (0, 23, 124, 130):
            with self.subTest(status=status), tempfile.TemporaryDirectory() as folder:
                output = Path(folder)
                with mock.patch.object(run, "launch", return_value=status), mock.patch("sys.stderr"):
                    self.assertEqual(run.launch_with_plan(None, output, [], None, plan), status or 1)
                self.assertFalse((output / "siv8-capture/plan.json").exists())

    def test_verify_requires_matching_result_and_png(self):
        plan = run.frame_plan(None, None, "1000000")
        entry = {"frame": 1000000, "appTime": 1.0, "sceneTime": 0, "width": 480, "height": 320,
                 "file": "frame-1000000.png"}
        result = {"version": 1, "completedFrames": 1000001, "captures": [entry]}
        with tempfile.TemporaryDirectory() as folder:
            directory = Path(folder)
            record = directory / "result.json"
            record.write_text(json.dumps(result))
            with self.assertRaises(FileNotFoundError):
                run.verify_result(directory, plan)
            png = directory / entry["file"]
            image = (ASSETS / "example/windmill.png").read_bytes()
            png.write_bytes(image[:-12])
            with self.assertRaisesRegex(ValueError, "Incomplete PNG"):
                run.verify_result(directory, plan)
            png.write_bytes(image)
            run.verify_result(directory, plan)
            for change in ({"version": True}, {"completedFrames": 1}, {"captures": []},
                           {"captures": [dict(entry, frame=0)]}, {"captures": [dict(entry, width=1)]},
                           {"captures": [dict(entry, appTime=None)]}):
                with self.subTest(change=change), self.assertRaises(ValueError):
                    record.write_text(json.dumps(result | change))
                    run.verify_result(directory, plan)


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

    def test_invalid_frame_options_before_build(self):
        (self.root / "Main.cpp").write_text("void Main() {}")
        for args in (("--frames", "0"), ("--frames", "2147483648"), ("--fixed-fps", "60"),
                     ("--frames", "1", "--fixed-fps", "0"), ("--frames", "1", "--fixed-fps", "1.5"),
                     ("--frames", "1", "--fixed-fps", "2147483648"), ("--capture", ""),
                     ("--capture", "0,,2"), ("--capture", "-1"), ("--capture", "2147483647"),
                     ("--frames", "2", "--capture", "2"), ("--build-only", "--capture", "0"),
                     ("--build-only", "--frames", "1")):
            with self.subTest(args=args):
                self.invoke("Main.cpp", *args, expected=2)
                self.assertFalse(self.output.exists())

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
        summary = self.invoke("Main.cpp", "--reuse-engine", "--frames", "2147483647",
                              "--timeout", "1", expected=124)
        self.assertIn("Timed out", summary)
        self.assertTrue((self.output / "run.log").is_file())
        self.assertFalse((self.output / "siv8-capture/plan.json").exists())
        self.assertNotIn("xcodebuild", (self.output / "build.log").read_text())

    def test_frame_limit_and_early_return(self):
        (self.root / "Main.cpp").write_text("""# include <Siv3D.hpp>
# undef NDEBUG
# include <cassert>

void Main()
{
    assert(not Scene::GetFixedDeltaTime());
    int count = 0;
    while (System::Update())
    {
        if (System::GetCommandLineArgs().contains(U"early")) { return; }
        ++count;
    }
    assert(count == 1);
    assert(not System::Update());
    assert(Scene::FrameCount() == 1);
}
""")
        self.invoke("Main.cpp", "--frames", "1", "--timeout", "15")
        directory = self.output / "siv8-capture"
        self.assertEqual(list(directory.iterdir()), [directory / "result.json"])
        self.assertEqual(json.loads((directory / "result.json").read_bytes()),
                         {"version": 1, "completedFrames": 1, "captures": []})

        self.output = self.root / "early"
        summary = self.invoke("Main.cpp", "--reuse-engine", "--capture", "0", "--timeout", "15",
                              "--", "early", expected=1)
        self.assertIn("result.json", summary)
        self.assertEqual(list((self.output / "siv8-capture").iterdir()), [])

    def test_conflict_and_save_failure_preserve_completed_images(self):
        (self.root / "Main.cpp").write_text("""# include <Siv3D.hpp>

void Main()
{
    const bool conflict = System::GetCommandLineArgs().contains(U"conflict");
    if (not conflict) { FileSystem::CreateDirectories(U"siv8-capture/frame-000001.png/"); }
    while (System::Update())
    {
        Scene::Rect().draw(Palette::Green);
        if (conflict) { Scene::SetFixedDeltaTime(30_Hz); }
    }
}
""")
        for case, reason in [("conflict", "60 Hz"), ("save", "frame-000001.png")]:
            with self.subTest(case=case):
                self.output = self.root / case
                self.invoke("Main.cpp", "--fixed-fps", "60", "--capture", "0,1", "--timeout", "15",
                            "--", case, expected=1)
                directory = self.output / "siv8-capture"
                self.assertTrue((directory / "frame-000000.png").is_file())
                self.assertFalse((directory / "frame-000001.png").is_file())
                self.assertFalse((directory / "result.json").exists())
                self.assertIn(reason, (self.output / "run.log").read_text())

    def test_capture_colors_clocks_and_relaunch(self):
        source = """# include <Siv3D.hpp>
# undef NDEBUG
# include <cassert>

void Main()
{
    const auto& args = System::GetCommandLineArgs();
    if (args.contains(U"relaunch"))
    {
        assert(not Scene::GetFixedDeltaTime());
        for (int i = 0; i < 5; ++i) { assert(System::Update()); }
        return;
    }
    assert(args.size() == 5);
    assert((args[1] == U"--capture") && (args[2] == U"app") && (args[3] == U"--frames") && (args[4] == U"9"));
    assert(Scene::FrameCount() == 0);
    assert(Scene::GetFixedDeltaTime() == Duration{ 1.0 / 60 });
    Scene::SetFixedDeltaTime(1.0 / 60);
    Scene::SetTimeScale(0.5);
    const auto output = FileSystem::CurrentDirectory();
    const auto directory = output + U"siv8-capture/";
    assert(not FileSystem::Exists(directory + U"plan.json"));
    assert(FileSystem::ChangeCurrentDirectory(U"example/"));

    constexpr Size small{ 80, 60 }, large{ 128, 72 };
    constexpr Color colors[]{ Palette::Red, Palette::Lime, Palette::Blue, Palette::Magenta };
    Scene::Configure(SceneConfig::Fixed(small));
    Scene::Rect().draw(Palette::Black); // Preparation, outside frame 0
    int i = 0;
    while (System::Update())
    {
        assert((i < 4) && (Scene::FrameCount() == (i + 1)));
        assert(Scene::AppTime() == (i / 60.0));
        assert(ScreenCapture::HasNewFrame() == (i == 2));
        if (i == 1)
        {
            assert(not ScreenCapture::GetFrame());
            ScreenCapture::RequestCurrentFrame();
            Scene::SetPaused(true);
        }
        if (i == 2)
        {
            assert((ScreenCapture::GetFrame() == Image{ small, colors[1] }));
            Scene::Configure(SceneConfig::Fixed(large));
            Scene::SetMSAASampleCount(MSAASampleCount::NoMSAA);
        }
        Scene::Rect().draw(colors[i]);
        ++i;
    }
    assert((i == 4) && (Scene::FrameCount() == 4));
    assert(FileSystem::ChangeCurrentDirectory(output));
    assert(not ScreenCapture::HasNewFrame());
    assert((ScreenCapture::GetFrame() == Image{ small, colors[1] }));
    assert((Image{ directory + U"frame-000000.png" } == Image{ small, colors[0] }));
    assert((Image{ directory + U"frame-000001.png" } == Image{ small, colors[1] }));
    assert((Image{ directory + U"frame-000003.png" } == Image{ large, colors[3] }));
}
"""
        (self.root / "Main.cpp").write_text(source)
        self.invoke("Main.cpp", "--fixed-fps", "60", "--capture", "3,1,0,1", "--timeout", "15",
                    "--", "--capture", "app", "--frames", "9")
        self.assertEqual((self.root / "Main.cpp").read_text(), source)
        directory = self.output / "siv8-capture"
        self.assertEqual({p.name for p in directory.iterdir()},
                         {"result.json", "frame-000000.png", "frame-000001.png", "frame-000003.png"})
        result = json.loads((directory / "result.json").read_bytes())
        self.assertEqual(result["completedFrames"], 4)
        self.assertEqual([c["frame"] for c in result["captures"]], [0, 1, 3])
        for capture in result["captures"]:
            self.assertAlmostEqual(capture["appTime"], capture["frame"] / 60)
            self.assertAlmostEqual(capture["sceneTime"], 1 / 120 if capture["frame"] else 0)

        binary = self.output / APP / "Contents/MacOS/Siv3D-Sample"
        again = subprocess.run([binary, "relaunch"], cwd=self.output, capture_output=True, timeout=15)
        self.assertEqual(again.returncode, 0, again.stderr.decode("utf-8", "replace"))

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
    while (System::Update())
    {
        picture.resized(Width, 240).draw();
        font(U"風車").draw(10, 10);
        ScreenCapture::SaveCurrentFrameTo(U"frame.png");
        System::Exit(23);
    }
    if (ScreenCapture::HasNewFrame()) { std::puts("frame received"); }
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
        self.assertFalse((self.output / "siv8-capture").exists())
        self.assertNotIn("AppAutomation.o", (self.output / "build.log").read_text())

        self.output = self.root / "explicit exit"
        self.invoke(source.name, "--program", "2", "--reuse-engine", "--capture", "0",
                    "--timeout", "15", "--", "青い 星", expected=23)
        run.verify_result(self.output / "siv8-capture", run.frame_plan(None, None, "0"))
        self.assertIn("frame received", (self.output / "run.log").read_text())


if __name__ == "__main__":
    unittest.main()
