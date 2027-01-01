#!/usr/bin/env python3
"""Regression checks for run.py. Integration cases need a desktop and the host C++ toolchain."""

import io
import json
from pathlib import Path
import platform
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import unittest
from unittest import mock

import run


RUNNER = Path(__file__).resolve().with_name("run.py")
WINDOWS = sys.platform == "win32"
ASSETS = RUNNER.parents[1] / ("WindowsDesktop" if WINDOWS else "macOS") / "App"
APP = Path("Siv3D-Sample.exe" if WINDOWS else "Siv3D-Sample.app")
BINARY = APP if WINDOWS else APP / "Contents/MacOS/Siv3D-Sample"
VIDEO_WRITER = "record_windows.cpp" if WINDOWS else "record_macos.mm"
FIRST = "```cpp\n#include <Siv3D.hpp>\nvoid Main() { missing_symbol(); }\n```\n"
ASSERTIONS = """# include <Siv3D.hpp>
# undef NDEBUG
# include <cassert>
# ifdef _WIN32
# include <cstdlib>
// Report failed assertions in run.log without waiting for a dialog.
namespace
{
    const int32 errorMode = _set_error_mode(_OUT_TO_STDERR);
    const auto abortBehavior = _set_abort_behavior(0, _CALL_REPORTFAULT);
}
# endif
"""


class FramePlanTests(unittest.TestCase):
    def test_normalization_and_limits(self):
        self.assertIsNone(run.frame_plan(None, None, None))
        self.assertEqual(run.frame_plan("1", None, None), {"version": run.AUTOMATION_VERSION, "frames": 1, "capture": []})
        self.assertEqual(run.frame_plan(None, "60", "76,60,0,60"),
                         {"version": run.AUTOMATION_VERSION, "frames": 77, "fixedFPS": 60, "capture": [0, 60, 76]})
        self.assertEqual(run.frame_plan("8", None, "0,1")["frames"], 8)
        self.assertEqual(run.frame_plan(None, "2147483647", "2147483646")["frames"], 2147483647)

    def test_seed_plan_and_limits(self):
        for value in (0, 1, 2**53 + 1, 2**64 - 1):
            with self.subTest(value=value):
                self.assertEqual(run.frame_plan("2", None, None, seed=str(value)),
                                 {"version": run.AUTOMATION_VERSION, "frames": 2, "capture": [], "seed": value})
        self.assertEqual(run.frame_plan(None, "30", "0,4", seed="0007"),
                         {"version": run.AUTOMATION_VERSION, "frames": 5, "capture": [0, 4], "fixedFPS": 30, "seed": 7})
        for invalid in ("", "-1", "+1", "0x20", "1_000", "1.0", "1e3", str(2**64)):
            with self.subTest(seed=invalid), self.assertRaisesRegex(ValueError, "--seed"):
                run.frame_plan("2", None, None, seed=invalid)

    def test_verify_seed(self):
        with tempfile.TemporaryDirectory() as folder:
            directory = Path(folder)
            record = directory / "result.json"
            plan = run.frame_plan("1", None, None, seed="0")
            result = {"version": run.AUTOMATION_VERSION, "completedFrames": 1, "captures": []}
            record.write_text(json.dumps(result | {"seed": 0}))
            run.verify_result(directory, plan)
            for change in ({}, {"seed": None}, {"seed": False}, {"seed": 0.0}, {"seed": 1}, {"seed": "0"}):
                with self.subTest(change=change), self.assertRaisesRegex(ValueError, "seed"):
                    record.write_text(json.dumps(result | change))
                    run.verify_result(directory, plan)
            record.write_text(json.dumps(result | {"seed": 0}))
            with self.assertRaisesRegex(ValueError, "seed"):
                run.verify_result(directory, run.frame_plan("1", None, None))

    def test_recording_duration_and_range(self):
        for duration in ("15s", "900f"):
            self.assertEqual(run.frame_plan(None, None, None, record=duration),
                             {"version": run.AUTOMATION_VERSION, "frames": 900, "capture": [], "fixedFPS": 60,
                              "record": {"format": "mp4", "start": 0, "count": 900}})
        plan = run.frame_plan(None, "100", "77,7,7", record="0.55s", record_format="png", start_frame="5")
        self.assertEqual(plan, {"version": run.AUTOMATION_VERSION, "frames": 78, "capture": [7, 77], "fixedFPS": 100,
                                "record": {"format": "png", "start": 5, "count": 55}})
        self.assertEqual(run.recording_frames("0.10000000000000000000000000001s", 10), 2)
        self.assertEqual(run.recording_frames("0.00001s", 60), 1)
        plan = run.frame_plan(None, None, "0", record="2147483646f", start_frame="1")
        self.assertEqual(plan["frames"], 2147483647)
        self.assertEqual(plan["capture"], [0])
        for duration in ("", "5", "-1s", "0s", "0f", "0.0s", "1e2s", "1.5f", "2147483648f",
                         "35791394.12s", "inf", "nan"):
            with self.subTest(duration=duration), self.assertRaises(ValueError):
                run.recording_frames(duration, 60)

    def test_input_plan(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "操作.json"
            updates = [{"frame": 0, "keys": ["Space", "D", "1", "Equal_US"], "cursor": [12.5, -32767]},
                       {"frame": 2, "buttons": ["Left", "Right", "Middle"], "wheel": -0.75},
                       {"frame": 3, "buttons": [], "keys": []}]
            path.write_text(json.dumps(updates), encoding="utf-8")
            plan = run.frame_plan(None, "30", "0,3", input_path=path)
            self.assertEqual(plan, {"version": run.AUTOMATION_VERSION, "frames": 4, "fixedFPS": 30, "capture": [0, 3],
                                    "input": [updates[0] | {"keys": [32, 68, 49, 187]},
                                              updates[1] | {"buttons": [0, 1, 2]}, updates[2]]})
            recorded = run.frame_plan(None, None, None, record="2f", start_frame="2", input_path=path)
            self.assertEqual(recorded["version"], run.AUTOMATION_VERSION)
            self.assertEqual(recorded["fixedFPS"], 60)
            self.assertEqual(recorded["input"], plan["input"])
            self.assertEqual(recorded["record"]["start"], 2)
            seeded = run.frame_plan(None, None, None, record="2f", start_frame="2", input_path=path, seed="42")
            self.assertEqual(seeded, recorded | {"seed": 42})

    def test_invalid_input_updates(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "keys.json"
            for payload in ("[", "{}", "[]", "[0]", '[{"frame":0}]', '[{"keys":[],"wheel":0}]',
                            '[{"frame":0,"keys":[],"keys":["Z"]}]', '[{"frame":false,"wheel":1}]',
                            '[{"frame":1.0,"wheel":1}]', '[{"frame":-1,"wheel":1}]',
                            '[{"frame":2,"wheel":1}]', '[{"frame":1,"wheel":1},{"frame":1,"wheel":1}]',
                            '[{"frame":1,"wheel":1},{"frame":0,"wheel":1}]'):
                with self.subTest(payload=payload), self.assertRaisesRegex(ValueError, "--input"):
                    path.write_text(payload)
                    run.frame_plan("2", "60", None, input_path=path)
            for field in ({"key": []}, {"keys": "D"}, {"keys": [1]}, {"keys": ["NotAKey"]},
                          {"keys": ["A", "A"]}, {"keys": ["Colon_JIS", "Semicolon_US"]},
                          {"buttons": ["Left", "Left"]}, {"buttons": ["L"]}, {"buttons": None},
                          {"cursor": [0]}, {"cursor": "xy"}, {"cursor": [True, 2]},
                          {"cursor": [32768, 0]}, {"wheel": -32768}, {"wheel": True},
                          {"wheel": float("inf")}, {"cursor": [0, float("nan")]}):
                with self.subTest(field=field), self.assertRaisesRegex(ValueError, "--input"):
                    path.write_text(json.dumps([{"frame": 0, **field}]))
                    run.frame_plan("2", "60", None, input_path=path)

    def test_input_focus_warning(self):
        with tempfile.TemporaryDirectory() as folder:
            output = Path(folder)
            path = output / "input.json"
            path.write_text('[{"frame":0,"keys":["A"]}]')
            plan = run.frame_plan("2", "60", None, input_path=path)
            directory = output / "siv8-capture"
            record = directory / "result.json"
            result = {"version": run.AUTOMATION_VERSION, "completedFrames": 2, "captures": []}

            def launch(*args):
                record.write_text(json.dumps(result | {"firstUnfocusedFrame": 0}))
                return 0

            with mock.patch.object(run, "launch", launch), mock.patch("sys.stdout"), \
                    mock.patch("sys.stderr", new_callable=io.StringIO) as warnings:
                self.assertEqual(run.launch_with_plan(None, output, [], None, plan), 0)
            self.assertIn("unfocused at frame 0", warnings.getvalue())
            record.write_text(json.dumps(result))
            self.assertIsNone(run.verify_result(directory, plan))
            for frame in (-1, 2, False, None):
                record.write_text(json.dumps(result | {"firstUnfocusedFrame": frame}))
                with self.subTest(frame=frame), self.assertRaisesRegex(ValueError, "firstUnfocusedFrame"):
                    run.verify_result(directory, plan)

    def test_engine_cache_requires_matching_marker(self):
        with tempfile.TemporaryDirectory() as folder:
            products = Path(folder)
            ready = products / "engine.ready"
            library = products / "libSiv3D.a"
            library.touch()
            for marker in (b"", f"{run.AUTOMATION_VERSION - 1}\n".encode()):
                ready.write_bytes(marker)
                with self.assertRaisesRegex(run.BuildError, "without --reuse-engine"):
                    run.check_engine_cache(ready, products, [library])
            ready.write_bytes(run.ENGINE_CACHE_MARKER)
            run.check_engine_cache(ready, products, [library])

    def test_windows_engine_cache(self):
        with tempfile.TemporaryDirectory() as folder, mock.patch.object(run, "build_step") as build:
            cache = Path(folder)
            log = cache / "build.log"
            library = cache / "lib/siv3d/Siv3D.lib"
            library.parent.mkdir(parents=True)
            library.write_bytes(b"lib")
            with self.assertRaisesRegex(run.BuildError, "without --reuse-engine"):
                run.windows_engine(log, cache, "key", True)
            run.windows_engine(log, cache, "key", False)
            self.assertEqual(run.windows_engine(log, cache, "key", True), cache / "lib")
            with self.assertRaisesRegex(run.BuildError, "without --reuse-engine"):
                run.windows_engine(log, cache, "changed", True)
            library.write_bytes(b"replaced")
            with self.assertRaisesRegex(run.BuildError, "without --reuse-engine"):
                run.windows_engine(log, cache, "key", True)
            build.assert_called_once()
            build.side_effect = run.BuildError("C1001")
            with self.assertRaisesRegex(run.BuildError, "C1001"):
                run.windows_engine(log, cache, "key", False)
            self.assertFalse((cache / "engine.ready").exists())
            self.assertEqual(build.call_count, 2)
            library.unlink()
            with self.assertRaisesRegex(run.BuildError, "Missing"):
                run.windows_engine(log, cache, "key", True)

    def test_output_outside_platform_apps(self):
        for root in (run.MAC, run.WINDOWS):
            with self.assertRaisesRegex(ValueError, "platform App"):
                run.output_directory(root / "App/engine/run-output")

    def test_cleanup_and_exit_priority_without_result(self):
        plan = run.frame_plan(None, None, "0", record="1f")
        for status in (0, 23, 124, 130):
            with self.subTest(status=status), tempfile.TemporaryDirectory() as folder:
                output = Path(folder)
                directory = output / "siv8-capture"
                partial = directory / "recording.tmp.mp4"

                def launch(*args):
                    self.assertEqual(json.loads((directory / "plan.json").read_bytes()), plan)
                    partial.touch()
                    (directory / "recording.mp4").touch()
                    return status

                with mock.patch.object(run, "launch", launch), mock.patch("sys.stderr"):
                    self.assertEqual(run.launch_with_plan(None, output, [], None, plan), status or 1)
                self.assertFalse((directory / "plan.json").exists())
                self.assertEqual(partial.exists(), status not in (124, 130))
                self.assertTrue((directory / "recording.mp4").exists())

    def test_verify_png_sequence_and_overlap(self):
        plan = run.frame_plan(None, None, "2", record="3f", start_frame="1", record_format="png")
        entry = {"frame": 2, "appTime": 2 / 60, "sceneTime": 0, "width": 480, "height": 320,
                 "file": "frame-000002.png"}
        result = {"version": run.AUTOMATION_VERSION, "completedFrames": 4, "captures": [entry],
                  "record": dict(plan["record"], fps=60, width=480, height=320)}
        with tempfile.TemporaryDirectory() as folder:
            directory = Path(folder)
            record = directory / "result.json"
            record.write_text(json.dumps(result), encoding="utf-8-sig")
            image = (ASSETS / "example/windmill.png").read_bytes()
            for index in (1, 2):
                (directory / f"frame-{index:06d}.png").write_bytes(image)
            with self.assertRaisesRegex(FileNotFoundError, "frame-000003.png"):
                run.verify_result(directory, plan)
            (directory / "frame-000003.png").write_bytes(image)
            with mock.patch.object(run, "verify_png", wraps=run.verify_png) as verify:
                run.verify_result(directory, plan)
                self.assertEqual(verify.call_count, 3)
            entry["width"] = 1
            record.write_text(json.dumps(result))
            with self.assertRaisesRegex(ValueError, "differ from the recording"):
                run.verify_result(directory, plan)

    def test_verify_mp4_and_record_metadata(self):
        plan = run.frame_plan(None, None, None, record="1f")
        recording = dict(plan["record"], fps=60, width=320, height=240, file="recording.mp4", timing={})
        result = {"version": run.AUTOMATION_VERSION, "completedFrames": 1, "captures": [], "record": recording}
        with tempfile.TemporaryDirectory() as folder:
            directory = Path(folder)
            record = directory / "result.json"
            record.write_text(json.dumps(result))
            movie = directory / "recording.mp4"
            for invalid in (b"", b"bad header for MP4"):
                movie.write_bytes(invalid)
                with self.assertRaisesRegex(ValueError, "MP4 header"):
                    run.verify_result(directory, plan)
            movie.write_bytes(b"\0\0\0\x14ftypisom\0\0\0\0isom")
            run.verify_result(directory, plan)
            for change in ({"count": True}, {"start": 1}, {"fps": 30}, {"format": "png"},
                           {"file": "elsewhere.mp4"}, {"height": 0}):
                with self.subTest(change=change), self.assertRaises(ValueError):
                    record.write_text(json.dumps(dict(result, record=recording | change)))
                    run.verify_result(directory, plan)

    def test_verify_requires_matching_result_and_png(self):
        plan = run.frame_plan(None, None, "1000000")
        entry = {"frame": 1000000, "appTime": 1.0, "sceneTime": 0, "width": 480, "height": 320,
                 "file": "frame-1000000.png"}
        result = {"version": run.AUTOMATION_VERSION, "completedFrames": 1000001, "captures": [entry]}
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
            for change in ({"version": run.AUTOMATION_VERSION - 1}, {"version": float(run.AUTOMATION_VERSION)},
                           {"completedFrames": 1}, {"captures": []},
                           {"captures": [dict(entry, frame=0)]}, {"captures": [dict(entry, width=1)]},
                           {"captures": [dict(entry, appTime=None)]}):
                with self.subTest(change=change), self.assertRaises(ValueError):
                    record.write_text(json.dumps(result | change))
                    run.verify_result(directory, plan)


@unittest.skipUnless((WINDOWS and platform.machine().lower() in ("amd64", "x86_64"))
                     or (sys.platform == "darwin" and platform.machine() == "arm64"),
                     "Windows x64 or macOS on Apple Silicon")
class RunnerTests(unittest.TestCase):
    def setUp(self):
        folder = Path(tempfile.mkdtemp()).resolve()
        self.addCleanup(self.remove_output, folder)
        self.root = folder / "作例 テスト"
        self.root.mkdir()
        self.output = self.root / "実行 結果"

    @staticmethod
    def remove_output(folder):
        # After a forced exit Windows can briefly retain a handle to run.log.
        # Only wait on a sharing violation during cleanup.
        deadline = time.monotonic() + 5
        while True:
            try:
                shutil.rmtree(folder)
                return
            except PermissionError as error:
                if not WINDOWS or error.winerror != 32 or time.monotonic() >= deadline:
                    raise
                time.sleep(0.1)

    def invoke(self, source, *args, expected=0):
        result = subprocess.run([sys.executable, RUNNER, source, "--output", self.output, *args],
                                cwd=self.root, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        output = result.stdout.decode("utf-8")
        if WINDOWS and (result.returncode != expected or "C1001" in output):
            # Preserve diagnostics before automatic cleanup of the sample and assets.
            logs = Path(tempfile.mkdtemp(prefix="siv8-run-failure-"))
            for name in ("build.log", "run.log"):
                if (self.output / name).is_file():
                    shutil.copyfile(self.output / name, logs / name)
            (logs / "runner.txt").write_bytes(result.stdout)
            self.fail(f"Expected {expected}, got {result.returncode}. Logs: {logs}\n{output}")
        self.assertEqual(result.returncode, expected, output)
        return output

    def test_inputs_and_existing_output(self):
        doc = "作例.md"
        other = "macos" if WINDOWS else "windows"
        (self.root / doc).write_text(FIRST + f"```cpp {other}\nvoid Main() {{}}\n```\n", encoding="utf-8")
        choices = self.invoke(doc, expected=2)
        self.assertIn("--program 1  作例.md:2", choices)
        self.assertIn("--program 2  作例.md:6", choices)
        self.assertIn(f"{other} only", self.invoke(doc, "--program", "2", expected=2))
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
        (self.root / "input.json").write_text('[{"frame":0,"keys":["Z"]}]')
        for args in (("--frames", "0"), ("--frames", "2147483648"), ("--fixed-fps", "60"),
                     ("--seed", "0"), ("--seed", str(2**64), "--frames", "1"),
                     ("--input", "input.json", "--fixed-fps", "60"),
                     ("--input", "input.json", "--frames", "3"),
                     ("--input", "missing.json", "--fixed-fps", "60", "--frames", "3"),
                     ("--frames", "1", "--fixed-fps", "0"), ("--frames", "1", "--fixed-fps", "1.5"),
                     ("--frames", "1", "--fixed-fps", "2147483648"), ("--capture", ""),
                     ("--capture", "0,,2"), ("--capture", "-1"), ("--capture", "2147483647"),
                     ("--frames", "2", "--capture", "2"), ("--build-only", "--capture", "0"),
                     ("--build-only", "--frames", "1"), ("--build-only", "--record", "1f"),
                     ("--format", "mp4"), ("--frames", "1", "--start-frame", "0"),
                     ("--record", "1s", "--format", "gif"), ("--record", "1.5f"),
                     ("--record", "2f", "--start-frame", "-1"),
                     ("--record", "2f", "--start-frame", "2147483646"),
                     ("--record", "2f", "--start-frame", "1", "--frames", "2"),
                     ("--record", "2f", "--capture", "2", "--frames", "2")):
            with self.subTest(args=args):
                self.invoke("Main.cpp", *args, expected=2)
                self.assertFalse(self.output.exists())

    def test_original_diagnostics_before_engine_build(self):
        (self.root / "作例.md").write_text(FIRST, encoding="utf-8")
        summary = self.invoke("作例.md", "--build-only", expected=1)
        self.assertRegex(summary, r"作例\.md(?::3:|\(3[,)])")
        self.assertIn("missing_symbol", summary)
        log = (self.output / "build.log").read_text(encoding="utf-8")
        self.assertIn("missing_symbol", log)
        self.assertNotIn("[Engine]", log)
        self.assertEqual(list(self.output.iterdir()), [self.output / "build.log"])

    def test_link_error(self):
        (self.root / "Main.cpp").write_text("void Main() { extern void MissingRoutine(); MissingRoutine(); }")
        summary = self.invoke("Main.cpp", "--build-only", expected=1)
        self.assertIn("Link failed", summary)
        self.assertIn("MissingRoutine", summary)
        self.assertFalse((self.output / APP).exists())

    @unittest.skipUnless(sys.platform == "darwin", "macOS SDK uses one Release library")
    def test_macos_release_library(self):
        source = """#include <Siv3D.hpp>
#include <cassert>
static_assert(SIV3D_LIBRARY_BUILD_DEBUG == 0);
void Main()
{
    int32 appChecks = 0, engineChecks = 0;
    assert(++appChecks == 1);
    SIV3D_ASSERT(++engineChecks == 1);
    if ((appChecks != SIV3D_BUILD(DEBUG)) || (engineChecks != 0))
    {
        System::Exit(2);
        return;
    }

    const auto throws = [](const auto input)
    {
        const auto caller = std::source_location::current();
        try { (void)ParseInt<uint16>(input, 10, caller); }
        catch (const ParseError& error)
        {
            return std::string_view{ error.location().file_name() } != caller.file_name();
        }
        return false;
    };
    if ((ParseInt<uint16>("42") != 42) || (Parse<int16>(U"-7") != -7)
        || !throws("bad") || !throws(U""))
    {
        System::Exit(1);
    }
}
"""
        for mode, define, args in (("RELEASE", "NDEBUG", ()), ("DEBUG", "DEBUG", ("--reuse-engine",))):
            with self.subTest(mode=mode):
                self.output = self.root / mode
                (self.root / "Main.cpp").write_text(
                    f"#define {define} 1\n" + source + f"static_assert(SIV3D_BUILD({mode}));\n",
                    encoding="utf-8")
                self.invoke("Main.cpp", "--no-pch", "--timeout", "15", *args)

    @unittest.skipUnless(WINDOWS, "WinMain and signed Windows exit status")
    def test_signed_exit_without_umbrella_header(self):
        (self.root / "Main.cpp").write_text(
            "#include <Siv3D/System.hpp>\nvoid Main() { s3d::System::Exit(-23); }\n")
        summary = self.invoke("Main.cpp", "--timeout", "15", expected=2**32 - 23)
        self.assertIn("status -23", summary)
        self.assertFalse((self.output / "siv8-capture").exists())

    def test_build_only_then_timeout_with_reused_engine(self):
        (self.root / "Main.cpp").write_text(
            "#include <Siv3D.hpp>\nvoid Main() { while (System::Update()) {} }\n")
        self.output.mkdir()
        self.invoke("Main.cpp", "--build-only", "--no-pch")
        self.assertTrue((self.output / BINARY).is_file())
        first = (self.output / "build.log").read_text(encoding="utf-8")
        self.assertIn("[Engine]", first)
        self.assertNotIn(VIDEO_WRITER, first)
        self.assertNotIn("/YuSiv3D.hpp", first)
        self.assertFalse((self.output / "run.log").exists())
        self.output = self.root / "repeat"
        summary = self.invoke("Main.cpp", "--reuse-engine", "--frames", "2147483647",
                              "--timeout", "1", expected=124)
        self.assertIn("Timed out", summary)
        self.assertTrue((self.output / "run.log").is_file())
        self.assertFalse((self.output / "siv8-capture/plan.json").exists())
        second = (self.output / "build.log").read_text(encoding="utf-8")
        self.assertNotIn("[Engine]", second)
        if WINDOWS:
            self.assertIn("/YuSiv3D.hpp", second)
            self.assertNotIn("/Zs", second)

    def test_frame_limit_and_early_return(self):
        (self.root / "Main.cpp").write_text(ASSERTIONS + """
void Main()
{
    assert(not Scene::GetFixedDeltaTime());
    int32 count = 0;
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
                         {"version": run.AUTOMATION_VERSION, "completedFrames": 1, "captures": []})

        self.output = self.root / "early"
        summary = self.invoke("Main.cpp", "--reuse-engine", "--capture", "0", "--timeout", "15",
                              "--", "early", expected=1)
        self.assertIn("result.json", summary)
        self.assertEqual(list((self.output / "siv8-capture").iterdir()), [])

    def test_conflict_and_save_failure_preserve_completed_images(self):
        (self.root / "Main.cpp").write_text("""# include <Siv3D.hpp>

void Main()
{
    const auto& args = System::GetCommandLineArgs();
    if (args.contains(U"save")) { FileSystem::CreateDirectories(U"siv8-capture/frame-000001.png/"); }
    while (System::Update())
    {
        if (args.contains(U"resize") && (Scene::FrameCount() == 2))
        {
            Scene::Configure(SceneConfig::Fixed({ 128, 72 }));
        }
        Scene::Rect().draw(Palette::Green);
        if (args.contains(U"conflict")) { Scene::SetFixedDeltaTime(30_Hz); }
    }
}
""")
        capture = ["--fixed-fps", "60", "--capture", "0,1"]
        sequence = ["--record", "2f", "--format", "png"]
        for case, reason, options in [("conflict", "60 Hz", capture), ("save", "frame-000001.png", capture),
                                      ("limit", "MaxDeltaTime", [*sequence, "--fixed-fps", "5"]),
                                      ("resize", "Resolution", sequence)]:
            with self.subTest(case=case):
                self.output = self.root / case
                summary = self.invoke("Main.cpp", *options, "--timeout", "15", "--", case, expected=1)
                directory = self.output / "siv8-capture"
                self.assertTrue((directory / "frame-000000.png").is_file())
                self.assertFalse((directory / "frame-000001.png").is_file())
                self.assertFalse((directory / "result.json").exists())
                self.assertIn("result.json", summary)
                if not WINDOWS:  # The Windows logger writes to OutputDebugStringW.
                    self.assertIn(reason, (self.output / "run.log").read_text(encoding="utf-8"))

    def test_png_recording_and_sparse_captures(self):
        (self.root / "Main.cpp").write_text(ASSERTIONS + """
void Main()
{
    assert(Scene::GetFixedDeltaTime() == (60_Hz).period());
    while (System::Update())
    {
        const int32 i = (Scene::FrameCount() - 1);
        if (i == 2) { Scene::Configure(SceneConfig::Fixed({ 128, 72 })); }
        if (i == 3) { ScreenCapture::RequestCurrentFrame(); }
        if (i == 5) { Scene::Configure(SceneConfig::Fixed({ 80, 60 })); }
        assert(ScreenCapture::HasNewFrame() == (i == 4));
        Scene::Rect().draw((i == 2) ? Palette::Red : (i == 3) ? Palette::Lime : Palette::Blue);
    }
    assert(Scene::FrameCount() == 8);
    assert((Image{ U"siv8-capture/frame-000002.png" } == Image{ Size{ 128, 72 }, Palette::Red }));
    assert((Image{ U"siv8-capture/frame-000003.png" } == Image{ Size{ 128, 72 }, Palette::Lime }));
    assert((Image{ U"siv8-capture/frame-000004.png" } == Image{ Size{ 128, 72 }, Palette::Blue }));
}
""")
        self.invoke("Main.cpp", "--record", "0.05s", "--format", "png", "--start-frame", "2",
                    "--capture", "0,3,6,3", "--frames", "8", "--timeout", "15")
        self.assertNotIn(VIDEO_WRITER, (self.output / "build.log").read_text(encoding="utf-8"))
        directory = self.output / "siv8-capture"
        self.assertEqual({p.name for p in directory.iterdir()},
                         {"result.json", *(f"frame-{i:06d}.png" for i in (0, 2, 3, 4, 6))})
        result = json.loads((directory / "result.json").read_bytes())
        self.assertEqual([c["frame"] for c in result["captures"]], [0, 3, 6])
        self.assertEqual(result["record"]["timing"]["sharedFrames"], 1)

    def assert_mp4(self, directory, count, fps):
        # Inspect the short, single-track files produced here. AVFoundation uses a 64-bit mdat size.
        def boxes(data):
            result = {}
            while data:
                size, name = struct.unpack_from(">I4s", data)
                header = 8
                if size == 1:
                    size, = struct.unpack_from(">Q", data, 8)
                    header = 16
                self.assertTrue(header <= size <= len(data), name)
                if name == b"trak":
                    self.assertNotIn(name, result)
                result[name] = data[header:size]
                data = data[size:]
            return result

        def timescale_and_duration(header):
            return struct.unpack_from(">IQ", header, 20) if header[0] else struct.unpack_from(">II", header, 12)

        file = boxes((directory / "recording.mp4").read_bytes())
        self.assertIn(b"mdat", file)
        movie = boxes(file[b"moov"])
        track = boxes(movie[b"trak"])
        media = boxes(track[b"mdia"])
        self.assertEqual(media[b"hdlr"][8:12], b"vide")
        samples = boxes(boxes(media[b"minf"])[b"stbl"])
        description = samples[b"stsd"]
        self.assertEqual(description[12:16], b"avc1")
        # Explicit primaries, transfer, and matrix prevent SD and HD decoders interpreting RGB differently.
        color = struct.pack(">HHH", 1, 13, 1)
        if WINDOWS or b"colrnclx" in description:
            self.assertIn(b"colrnclx" + color + b"\0", description)
        else:
            self.assertIn(b"colrnclc" + color, description)

        # At 60 fps, 17 correct sample durations can still yield a movie header one tick too short.
        movie_scale, movie_ticks = timescale_and_duration(movie[b"mvhd"])
        media_scale, media_ticks = timescale_and_duration(media[b"mdhd"])
        tkhd = track[b"tkhd"]
        track_ticks, = struct.unpack_from(">Q", tkhd, 28) if tkhd[0] else struct.unpack_from(">I", tkhd, 20)
        self.assertGreater(movie_scale, 0)
        self.assertGreater(media_scale, 0)
        self.assertEqual(movie_ticks * fps, count * movie_scale)
        self.assertEqual(track_ticks, movie_ticks)
        self.assertEqual(media_ticks * fps, count * media_scale)
        self.assertEqual(struct.unpack_from(">I", samples[b"stsz"], 8)[0], count)

        # No reordering or delayed start. Every sample j must start at j / fps.
        if b"edts" in track:
            edits = boxes(track[b"edts"])[b"elst"]
            self.assertEqual(struct.unpack_from(">IQqi" if edits[0] else ">IIii", edits, 4),
                             (1, movie_ticks, 0, 1 << 16))
        for _, offset in struct.iter_unpack(">II", samples.get(b"ctts", b"")[8:]):
            self.assertEqual(offset, 0)
        stts = samples[b"stts"]
        runs = list(struct.iter_unpack(">II", stts[8:]))
        self.assertEqual(len(runs), struct.unpack_from(">I", stts, 4)[0])
        self.assertEqual(sum(n for n, _ in runs), count)
        self.assertEqual(sum(n * delta for n, delta in runs), media_ticks)
        for _, delta in runs:
            self.assertEqual(delta * fps, media_scale)

    def test_mp4_one_frame_and_interrupted_recording(self):
        (self.root / "Main.cpp").write_text("""# include <Siv3D.hpp>

void Main()
{
    Scene::Configure(SceneConfig::Fixed({ 322, 182 }));
    while (System::Update())
    {
        if (Scene::FrameCount() == 2)
        {
            if (System::GetCommandLineArgs().contains(U"early")) { return; }
            Scene::Configure(SceneConfig::Fixed({ 640, 360 }));
        }
        Scene::Rect().draw(Palette::Red);
    }
}
""")
        # One sample needs its own duration. The pixel buffer's row stride can exceed 322 * 4.
        self.invoke("Main.cpp", "--record", "1f", "--fixed-fps", "29", "--timeout", "30")
        self.assert_mp4(self.output / "siv8-capture", 1, 29)
        for case in ("resize", "early"):
            with self.subTest(case=case):
                self.output = self.root / case
                self.invoke("Main.cpp", "--reuse-engine", "--record", "2f", "--capture", "0",
                            "--timeout", "30", "--", case, expected=1)
                directory = self.output / "siv8-capture"
                self.assertEqual({p.name for p in directory.iterdir()}, {"frame-000000.png"})

    def test_mp4_final_exit_and_timeout(self):
        (self.root / "Main.cpp").write_text("""# include <Siv3D.hpp>

void Main()
{
    Scene::Configure(SceneConfig::Fixed({ 320, 240 }));
    while (System::Update())
    {
        const int32 i = (Scene::FrameCount() - 1);
        Scene::Rect().draw((i % 2) ? Palette::Red : Palette::Blue);
        if ((i == 3) && System::GetCommandLineArgs().contains(U"delay")) { System::Sleep(5000); }
        if (i == 4) { System::Exit(23); }
    }
}
""")
        options = ["--record", "4f", "--start-frame", "1", "--fixed-fps", "30", "--capture", "2"]
        self.invoke("Main.cpp", *options, "--timeout", "30", expected=23)
        directory = self.output / "siv8-capture"
        run.verify_result(directory, run.frame_plan(None, "30", "2", record="4f", start_frame="1"))
        self.assertEqual({p.name for p in directory.iterdir()},
                         {"result.json", "recording.mp4", "frame-000002.png"})
        self.assert_mp4(directory, 4, 30)

        self.output = self.root / "timeout"
        self.invoke("Main.cpp", *options, "--reuse-engine", "--timeout", "2", "--", "delay", expected=124)
        directory = self.output / "siv8-capture"
        for name in ("result.json", "plan.json", "recording.mp4", "recording.tmp.mp4"):
            self.assertFalse((directory / name).exists())

    def test_mp4_timing_and_publication(self):
        (self.root / "Main.cpp").write_text(ASSERTIONS + """
void Main()
{
    Scene::Configure(SceneConfig::Fixed({ 320, 240 }));
    while (System::Update())
    {
        const int32 i = (Scene::FrameCount() - 1);
        if (i == 77)
        {
            assert(FileSystem::IsFile(U"siv8-capture/recording.tmp.mp4"));
            assert(not FileSystem::Exists(U"siv8-capture/recording.mp4"));
        }
        Scene::Rect().draw((i % 2) ? Palette::Red : Palette::Blue);
    }
}
""")
        self.invoke("Main.cpp", "--record", "17f", "--format", "mp4", "--fixed-fps", "60",
                    "--start-frame", "60", "--capture", "60,76", "--timeout", "30")
        self.assertIn(VIDEO_WRITER, (self.output / "build.log").read_text(encoding="utf-8"))
        directory = self.output / "siv8-capture"
        self.assert_mp4(directory, 17, 60)
        result = json.loads((directory / "result.json").read_bytes())
        self.assertEqual(result["completedFrames"], 77)
        self.assertEqual(result["record"]["timing"]["sharedFrames"], 0)

        # Relaunch the same binary with one destination occupied before the app starts.
        plan = run.frame_plan(None, "60", "60,76,77", record="17f", start_frame="60")
        launch = run.launch
        first, last, later = ("frame-000060.png", "frame-000076.png", "frame-000077.png")
        for name, saved in [(later, {first, last}), ("result.json.tmp", {first, last, later, "recording.mp4"}),
                            ("recording.mp4", {first}), ("recording.tmp.mp4", {first})]:
            with self.subTest(existing=name):
                directory.rename(self.root / ("before-" + name))

                def launch_with_existing(*args):
                    (directory / name).write_bytes(b"keep")
                    status = launch(*args)
                    self.assertEqual(status, 0)
                    return status

                with mock.patch.object(run, "launch", launch_with_existing), mock.patch("sys.stderr"), mock.patch("sys.stdout"):
                    self.assertEqual(run.launch_with_plan(self.output / BINARY, self.output, [], 30, plan), 1)
                self.assertEqual((directory / name).read_bytes(), b"keep")
                self.assertEqual({p.name for p in directory.iterdir()}, saved | {name})
                if "recording.mp4" in saved:
                    self.assert_mp4(directory, 17, 60)

    def test_seed_at_main_and_relaunch(self):
        source = ASSERTIONS + """
void Main()
{
    const auto& args = System::GetCommandLineArgs();
    if (args.contains(U"relaunch"))
    {
        assert(not Scene::GetFixedDeltaTime());
        for (int32 i = 0; i < 4; ++i) { assert(System::Update()); }
        return;
    }
    const bool replay = args.contains(U"replay");
    DefaultRNG expected{ replay ? uint64{ 0 } : UINT64_MAX };
    assert(GetDefaultRNG() == expected);
    assert(Random() == Random(expected));
    Scene::Configure(SceneConfig::Fixed({ 128, 72 }));
    int32 frame = 0;
    while (System::Update())
    {
        assert(Random(1, 6) == Random(1, 6, expected));
        assert(GetDefaultRNG() == expected);
        if (replay) { assert(KeySpace.down() == (frame == 0)); }
        ++frame;
    }
    assert(frame == 3);
}
"""
        (self.root / "Main.cpp").write_text(source)
        maximum = str(2**64 - 1)
        self.invoke("Main.cpp", "--seed", maximum, "--frames", "3", "--timeout", "15")
        binary = self.output / BINARY
        directory = self.output / "siv8-capture"
        directory.rename(self.root / "first")
        same = run.frame_plan("3", None, None, seed=maximum)
        self.assertEqual(run.launch_with_plan(binary, self.output, [], 15, same), 0)

        directory.rename(self.root / "second")
        path = self.root / "input.json"
        path.write_text('[{"frame":0,"keys":["Space"]}]')
        replay = run.frame_plan(None, None, None, seed="0", input_path=path, record="3f", record_format="png")
        self.assertEqual(run.launch_with_plan(binary, self.output, ["replay"], 15, replay), 0)
        again = subprocess.run([binary, "relaunch"], cwd=self.output, capture_output=True, timeout=15)
        self.assertEqual(again.returncode, 0, again.stderr.decode("utf-8", "replace"))

    def test_input_playback(self):
        source = ASSERTIONS + """
void Main()
{
    if (System::GetCommandLineArgs().contains(U"relaunch"))
    {
        assert(not Scene::GetFixedDeltaTime());
        for (int32 i = 0; i < 5; ++i) { assert(System::Update()); }
        return;
    }
    constexpr Size canvas{ 640, 360 };
    Scene::Configure(SceneConfig::Fixed(canvas));
    assert(Window::Resize(360, 220));
    int32 frame = 0;
    while (System::Update())
    {
        assert(frame < 4);
        assert(KeySpace.down() == (frame == 0));
        assert(KeySpace.pressed() == (frame < 3));
        assert(KeySpace.up() == (frame == 3));
        assert(KeySpace.pressedDuration() == Duration{ frame / 64.0 });
        assert(KeyZ.down() == (frame == 3));
        assert(Keyboard::GetAllInputs().contains(KeySpace));
        assert(MouseL.down() == (frame == 0));
        assert(MouseL.pressed() == (frame < 3));
        assert(MouseL.up() == (frame == 3));
        assert(MouseL.pressedDuration() == Duration{ frame / 64.0 });
        assert(Mouse::GetAllInputs().contains(MouseL));
        assert(Mouse::Wheel() == ((frame == 0) ? -2.5 : 0.0));
        const Vec2 start{ 15.25, 16.5 }, end{ 145.5, 68.25 };
        assert(Cursor::PosF().distanceFrom((frame < 2) ? start : end) < 1e-5);
        assert(Cursor::DeltaF().distanceFrom((frame == 2) ? (end - start) : Vec2{ 0, 0 }) < 1e-5);
        if (MouseL.down()) { Scene::Rect().draw(Palette::Red); }
        else if (MouseL.pressed()) { Scene::Rect().draw(Palette::Lime); }
        else if (KeyZ.down()) { Scene::Rect().draw(Palette::Blue); }
        ++frame;
    }
    assert(frame == 4);
    assert((Image{ U"siv8-capture/frame-000000.png" } == Image{ canvas, Palette::Red }));
    assert((Image{ U"siv8-capture/frame-000002.png" } == Image{ canvas, Palette::Lime }));
    assert((Image{ U"siv8-capture/frame-000003.png" } == Image{ canvas, Palette::Blue }));
}
"""
        (self.root / "Main.cpp").write_text(source)
        updates = [{"frame": 0, "keys": ["Space"], "buttons": ["Left"], "cursor": [15.25, 16.5], "wheel": -2.5},
                   {"frame": 2, "cursor": [145.5, 68.25]},
                   {"frame": 3, "keys": ["Z"], "buttons": []}]
        (self.root / "操作.json").write_text(json.dumps(updates))
        self.invoke("Main.cpp", "--input", "操作.json", "--fixed-fps", "64", "--capture", "0,3",
                    "--record", "2f", "--start-frame", "2", "--format", "png", "--timeout", "15")
        again = subprocess.run([self.output / BINARY, "relaunch"], cwd=self.output,
                               capture_output=True, timeout=15)
        self.assertEqual(again.returncode, 0, again.stderr.decode("utf-8", "replace"))

    def test_capture_colors_clocks_and_relaunch(self):
        source = ASSERTIONS + """
void Main()
{
    const auto& args = System::GetCommandLineArgs();
    if (args.contains(U"relaunch"))
    {
        assert(not Scene::GetFixedDeltaTime());
        for (int32 i = 0; i < 5; ++i) { assert(System::Update()); }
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
    int32 i = 0;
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

        binary = self.output / BINARY
        again = subprocess.run([binary, "relaunch"], cwd=self.output, capture_output=True, timeout=15)
        self.assertEqual(again.returncode, 0, again.stderr.decode("utf-8", "replace"))

    def test_run_selected_markdown_program(self):
        (self.root / "local.hpp").write_text("constexpr int32 Width = 320;\n")
        source = self.root / "複数 作例.md"
        target = "windows" if WINDOWS else "macos"
        source.write_text(FIRST + f"```c++ {target}" + """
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
""", encoding="utf-8")
        original = source.read_bytes()
        self.invoke(source.name, "--program", "2", "--timeout", "15", "--", "青い 星", expected=23)
        self.assertEqual(source.read_bytes(), original)
        self.assertFalse((self.root / "Main.cpp").exists())
        self.assertIn("frame received", (self.output / "run.log").read_text(encoding="utf-8"))
        frame = (self.output / "frame.png").read_bytes()
        self.assertEqual(frame[:8], b"\x89PNG\r\n\x1a\n")
        self.assertEqual(struct.unpack(">II", frame[16:24]), (320, 240))
        example = self.output / "example/windmill.png"
        self.assertFalse(example.samefile(ASSETS / "example/windmill.png"))
        if WINDOWS:
            for path in ("engine/dll/pdfium.dll", "engine/shader/d3d11/2d.vs"):
                self.assertTrue((self.output / path).is_file())
                self.assertFalse((self.output / path).samefile(ASSETS / path))
        else:
            contents = self.output / APP / "Contents"
            self.assertTrue((contents / "Resources/default.metallib").is_file())
            self.assertTrue((contents / "Frameworks/dll/libpdfium.dylib").is_file())
        self.assertFalse((self.output / "siv8-capture").exists())
        self.assertNotIn("[App automation]", (self.output / "build.log").read_text(encoding="utf-8"))

        self.output = self.root / "explicit exit"
        self.invoke(source.name, "--program", "2", "--reuse-engine", "--capture", "0",
                    "--timeout", "15", "--", "青い 星", expected=23)
        run.verify_result(self.output / "siv8-capture", run.frame_plan(None, None, "0"))
        self.assertIn("frame received", (self.output / "run.log").read_text(encoding="utf-8"))


if __name__ == "__main__":
    if WINDOWS:
        sys.stderr.reconfigure(encoding="utf-8", newline="\n")
    unittest.main()
