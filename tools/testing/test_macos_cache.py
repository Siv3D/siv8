#!/usr/bin/env python3
"""Check macOS cache selection during static initialization in fresh processes."""

from pathlib import Path
import plistlib
import shutil
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
PROBE = r"""
#include <Siv3D/FileSystem.hpp>
#include <Siv3D/SpecialFolder.hpp>
#include <cstdio>

int main()
{
    const auto& path = s3d::FileSystem::GetFolderPath(s3d::SpecialFolder::LocalAppData);
    std::puts(path.toUTF8().c_str());
}
"""


@unittest.skipUnless(sys.platform == "darwin", "Requires macOS")
class CacheTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        # Reuse the project's link inputs without starting the engine or a renderer.
        helpers = str(ROOT / "app-dev")
        sys.path.insert(0, helpers)
        cls.addClassCleanup(sys.path.remove, helpers)
        import run

        libraries, _ = run.project_inputs(ROOT / "Siv3D/lib/macOS/siv3d")
        scratch = tempfile.TemporaryDirectory(prefix="siv8-cache-")
        cls.addClassCleanup(scratch.cleanup)
        cls.root = Path(scratch.name)
        cls.probe = cls.root / "CacheProbe"
        subprocess.run([
            "xcrun", "clang++", "-std=c++23", f"-mmacosx-version-min={run.MIN_OS}",
            "-I", ROOT / "Siv3D/include", "-I", ROOT / "Siv3D/include/ThirdParty",
            "-x", "c++", "-", "-x", "none", *libraries, "-lobjc", "-Wl,-dead_strip",
            f"-Wl,-rpath,{ROOT / 'macOS/App/dll/dll'}", "-o", cls.probe,
        ], input=PROBE, text=True, check=True)

    def bundle(self, location, identifier=None):
        contents = self.root / location / "CacheProbe.app" / "Contents"
        executable = contents / "MacOS" / self.probe.name
        executable.parent.mkdir(parents=True)
        shutil.copy2(self.probe, executable)
        info = {"CFBundleExecutable": executable.name, "CFBundlePackageType": "APPL"}
        if identifier is not None:
            info["CFBundleIdentifier"] = identifier
        (contents / "Info.plist").write_bytes(plistlib.dumps(info))
        return executable

    def cache(self, executable):
        path = subprocess.check_output([executable], text=True).rstrip("\n")
        self.assertRegex(path, r"^/.+/Siv3DApp/[^/]+/$")
        return path

    def test_bundle_id(self):
        identifier = "org.siv3d.CacheProbe"
        self.assertTrue(self.cache(self.bundle("normal", identifier)).endswith(f"/{identifier}/"))

    def test_missing_and_empty_ids(self):
        first = self.bundle("first")
        cache = self.cache(first)
        self.assertIn("/CacheProbe-", cache)
        self.assertEqual(cache, self.cache(first))
        self.assertNotEqual(cache, self.cache(self.bundle("second")))
        self.assertIn("/CacheProbe-", self.cache(self.bundle("empty", "")))

    def test_unbundled(self):
        self.assertIn("/CacheProbe-", self.cache(self.probe))

    def test_long_executable_name(self):
        executable = self.root / ("x" * 240)
        shutil.copy2(self.probe, executable)
        leaf = Path(self.cache(executable)).name
        self.assertLessEqual(len(leaf.encode()), 255)
        self.assertNotEqual(leaf, executable.name)


if __name__ == "__main__":
    unittest.main()
