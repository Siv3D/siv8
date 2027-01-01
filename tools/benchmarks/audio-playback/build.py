#!/usr/bin/env python3
"""Build the real-output probe against the local macOS Release engine."""

from pathlib import Path
import platform
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "app-dev"))
from run import MAC, MIN_OS, PROJECT, project_inputs

if sys.platform != "darwin" or platform.machine() != "arm64" or len(sys.argv) != 2:
    sys.exit("Usage on Apple Silicon: python3 build.py OUTPUT_DIRECTORY")
out = Path(sys.argv[1]).resolve()
out.mkdir(parents=True, exist_ok=True)
products = out / "lib"
subprocess.run([
    "xcodebuild", "-quiet", "-project", PROJECT, "-scheme", "Siv3D",
    "-configuration", "Release", "-destination", "platform=macOS,arch=arm64",
    f"CONFIGURATION_BUILD_DIR={products}", "CODE_SIGNING_ALLOWED=NO", "build",
], check=True)
libraries, _ = project_inputs(products)
subprocess.run([
    "xcrun", "--sdk", "macosx", "clang++", "-std=c++23", "-O2", "-DNDEBUG",
    f"-mmacosx-version-min={MIN_OS}", "-I", ROOT / "Siv3D/include",
    "-I", ROOT / "Siv3D/include/ThirdParty", "-I", ROOT / "Siv3D/src",
    HERE / "Main.cpp", *libraries, "-lobjc", "-Wl,-dead_strip",
    f"-Wl,-rpath,{MAC}/App/dll/dll", "-o", out / "audio-playback",
], check=True)
