import contextlib
import fcntl
import io
import json
from pathlib import Path
import plistlib
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import mac_package_version as mac


class MacPackageVersionTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.project = self.root / "game clone"
        self.project.mkdir()
        (self.project / "GrandTheftAgent.uproject").write_text("{}")
        self.counter = self.project / "Build/Mac/game clone.PackageVersionCounter"
        self.config = self.project / "Intermediate/Build/Versions.xcconfig"
        engine = self.root / "UE 5.9/Engine"
        self.install = engine.parent
        self.script = engine / "Build/BatchFiles/Mac/UpdateVersionAfterBuild.sh"
        self.script.parent.mkdir(parents=True)
        (engine / "Build/Build.version").write_text(json.dumps({"Changelist": 60738873}))
        # Model the installed script's command-line contract, including the optional mirror.
        self.script.write_text('''set -eu
[[ $# == 3 && $2 == Mac ]]
counter="$1/Build/Mac/${1##*/}.PackageVersionCounter"
IFS=. read -r major minor <<< "$(cat "$counter")"
next="$major.$((minor + 1))"
printf %s "$next" > "$counter"
mkdir -p "$1/Intermediate/Build"
printf 'UE_MAC_BUILD_VERSION = %s.%s\\n' "$3" "$next" > "$1/Intermediate/Build/Versions.xcconfig"
''')
        self.old = self.app("previous", "60738873.0.8")
        kind = patch.object(mac.subprocess, "check_output", return_value="Mach-O arm64 executable")
        kind.start()
        self.addCleanup(kind.stop)
        stdout = contextlib.redirect_stdout(io.StringIO())
        stdout.__enter__()
        self.addCleanup(stdout.__exit__, None, None, None)

    def app(self, folder, version, **fields):
        app = self.root / folder / "Game.app"
        contents = app / "Contents"
        (contents / "MacOS").mkdir(parents=True, exist_ok=True)
        info = dict(CFBundleIdentifier="test.GrandTheftAgent", CFBundleVersion=version,
                    CFBundleExecutable="GrandTheftAgent-Mac-Shipping", CFBundlePackageType="APPL",
                    CFBundleSupportedPlatforms=["MacOSX"])
        info.update(fields)
        (contents / "Info.plist").write_bytes(plistlib.dumps(info, fmt=plistlib.FMT_BINARY))
        (contents / "MacOS" / info["CFBundleExecutable"]).touch(mode=0o755)
        pak = contents / "UE/GrandTheftAgent/Content/Paks/GrandTheftAgent-Mac.pak"
        pak.parent.mkdir(parents=True, exist_ok=True)
        pak.write_bytes(b"fixture")
        return app

    def prepare(self):
        mac.prepare(self.project, self.install, self.old)

    def test_seed_fresh_clone_and_preserve_higher_local_versions(self):
        self.prepare()
        self.assertEqual(self.counter.read_text(), "0.9")
        self.assertEqual(mac.config_version(self.config), (60738873, 0, 9))
        self.counter.write_text("0.12")
        self.prepare()
        self.assertEqual(mac.config_version(self.config), (60738873, 0, 13))
        self.counter.write_text("0.4")
        self.prepare()
        self.assertEqual(self.counter.read_text(), "0.14")
        self.assertEqual(mac.config_version(self.config), (60738873, 0, 14))

    def test_engine_changelist_controls_counter_series(self):
        self.old = self.app("previous", "60738872.1.99")
        self.prepare()
        self.assertEqual(self.counter.read_text(), "0.2")
        self.old = self.app("previous", "60738874.0.1")
        with self.assertRaisesRegex(ValueError, "changelist"):
            self.prepare()
        self.assertEqual(self.counter.read_text(), "0.2")

    def test_reject_malformed_or_newer_local_state_before_writing(self):
        self.prepare()
        for value in ("", "0.09", "1.3\n2.4", "0.9223372036854775807"):
            self.counter.write_text(value)
            with self.subTest(value=value), self.assertRaises(ValueError):
                self.prepare()
            self.assertEqual(self.counter.read_text(), value)
        self.counter.write_text("0.9")
        for content in ("", "UE_MAC_BUILD_VERSION = 60738874.0.1"):
            self.config.write_text(content)
            with self.subTest(content=content), self.assertRaises(ValueError):
                self.prepare()
            self.assertEqual(self.config.read_text(), content)
            self.assertEqual(self.counter.read_text(), "0.9")

    def test_refuse_build_in_progress_and_redirected_output(self):
        lock = self.project / "Saved/port-build.lock"
        lock.parent.mkdir()
        with lock.open("a") as held:
            fcntl.flock(held, fcntl.LOCK_EX)
            with self.assertRaisesRegex(ValueError, "Another build"):
                self.prepare()
        (self.project / "Intermediate").symlink_to(self.install / "Engine", target_is_directory=True)
        with self.assertRaisesRegex(ValueError, "checkout-local"):
            self.prepare()
        self.assertFalse(self.counter.exists())
        self.assertFalse(self.config.exists())

    def test_generated_directories_on_another_build_volume(self):
        for name in ("Saved", "Intermediate"):
            volume_dir = self.root / "build-volume" / name
            volume_dir.mkdir(parents=True)
            (self.project / name).symlink_to(volume_dir, target_is_directory=True)
        self.prepare()
        self.assertEqual(mac.config_version(self.config), (60738873, 0, 9))

    def test_verify_archive_versions_numerically_and_match_game(self):
        mac.verify(self.old, self.app("next", "60738873.0.10"))
        for value, fields in [
                ("60738873.0.8", {}), ("60738873.0.5", {}), ("60738872.1.99", {}),
                ("60738873.bad.9", {}), ("60738873.0.9", {"CFBundleIdentifier": "other.app"}),
                ("60738873.0.9", {"CFBundleExecutable": "GrandTheftAgent"}),
                ("60738873.0.9", {"CFBundleExecutable": "OtherGame"}),
                ("60738873.0.9", {"CFBundleSupportedPlatforms": ["iPhoneOS"]})]:
            with self.subTest(value=value, fields=fields), self.assertRaises(ValueError):
                mac.verify(self.old, self.app("next", value, **fields))

    def test_require_the_version_script_to_generate_both_outputs(self):
        self.script.write_text("exit 0\n")
        with self.assertRaises(FileNotFoundError):
            self.prepare()


if __name__ == "__main__":
    unittest.main()
