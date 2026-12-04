import plistlib
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import check_package_update as update


class PackageUpdateTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)

    def test_refuse_identical_packages_and_different_bundle_ids(self):
        old = {"package_sha256": "first", "bundle_id": "game.test"}
        for new, reason in ((dict(old), "identical"), (dict(old, package_sha256="second", bundle_id="other.app"), "identifier")):
            with self.subTest(reason=reason), patch.object(update, "package", side_effect=[old, new]):
                with self.assertRaisesRegex(ValueError, reason):
                    update.package_pair("old", "new")

    def test_accept_update_containing_only_cooked_content(self):
        apps = []
        for revision, data in (("old", b"first map"), ("new", b"updated map")):
            app = self.root / revision / "Game.app"
            contents = app / "Contents"
            (contents / "MacOS").mkdir(parents=True)
            executable = contents / "MacOS/GrandTheftAgent"
            executable.write_bytes(b"same executable")
            executable.chmod(0o755)
            (contents / "Info.plist").write_bytes(plistlib.dumps({
                "CFBundleIdentifier": "game.test", "CFBundleExecutable": executable.name}))
            pak = contents / "UE/GrandTheftAgent/Content/Paks/GrandTheftAgent-Mac.pak"
            pak.parent.mkdir(parents=True)
            pak.write_bytes(data)
            apps.append(app)
        with patch.object(update.subprocess, "check_output", return_value="Mach-O executable"):
            old, new = update.package_pair(*apps)
        self.assertEqual(old["executable_sha256"], new["executable_sha256"])
        self.assertNotEqual(old["package_sha256"], new["package_sha256"])

    def test_refuse_unsafe_bundle_id_shipping_or_missing_cooked_content(self):
        app = self.root / "Game.app"
        contents = app / "Contents"
        contents.mkdir(parents=True)
        for bundle, exe, reason in (("../outside", "GrandTheftAgent", "Identifier"),
                                    ("game.test", "GrandTheftAgent-Mac-Shipping", "Development"),
                                    ("game.test", "GrandTheftAgent", "cooked content")):
            with self.subTest(bundle=bundle, exe=exe):
                (contents / "Info.plist").write_bytes(plistlib.dumps({"CFBundleIdentifier": bundle,
                                                                     "CFBundleExecutable": exe}))
                (contents / "MacOS").mkdir(exist_ok=True)
                executable = contents / "MacOS" / exe
                executable.touch(mode=0o755)
                with self.assertRaisesRegex(ValueError, reason):
                    update.package(app)

    def quiet_run(self, *, stored_source=True, complete=b"done", rollback=b"done"):
        calls = []

        def game(stage, command, folder, env, timeout):
            selecting = stage == "old-select-language"
            self.assertEqual([arg for arg in command if arg.startswith("-language=")], ["-language=pl"] if selecting else [])
            self.assertIn("-EwaTest", command)
            self.assertIn(f'-UserDir="{self.root}/profile"', command)
            self.assertIn(f'-GameUserSettingsINI="{self.root}/GameUserSettings.ini"', command)
            profile = next(arg.split("=")[1] for arg in command if arg.startswith("-EwaTestProfile="))
            self.assertRegex(profile, r"^[0-9a-f]{32}$")
            calls.append((stage, command[0], profile))
            slot = self.root / "profile/Saved/SaveGames/QA" / f"Ewa-{profile.upper()}.sav"
            lines = ["LogInit: Build Configuration: Development"]
            if selecting:
                self.assertIn("-PortDriveTest", command)
                prefs = self.root / "GameUserSettings.ini"
                self.assertIsNone(update.saved_language(prefs))
                prefs.write_text("[Internationalization]\nLanguage=en\n")
                lines.append("LogTemp: Display: PORT language=pl")
            else:
                lines.append("LogTemp: Display: PORT language=en")
                if stored_source:
                    lines.append("LogInit: Overriding language with game user settings language configuration option (en).")
            if stage == "old-checkpoint":
                self.assertIn("-EwaEntryTest", command)
                self.assertIn("-EwaPauseAt=Bakery", command)
                slot.parent.mkdir(parents=True)
                slot.write_bytes(b"checkpoint")
                lines.extend(["LogTemp: Display: EWA_ENTRY_Q SENT from=/Game/Port/L_Quayside",
                              "LogTemp: Display: EWA_TEST CHECKPOINT_PASS target=Bakery phase=1 choice=Quiet saved=1"])
            elif stage == "new-complete":
                self.assertIn("-EwaContinueFrom=Bakery", command)
                slot.write_bytes(complete)
                lines.extend(["LogTemp: Display: EWA_TEST RECOVERY_PASS source=Bakery phase=1 choice=Quiet actors=restored",
                              "LogTemp: Display: EWA_TEST PASS waypoint=10 phase=3"])
            elif stage == "old-rollback":
                self.assertIn("-EwaResume", command)
                slot.write_bytes(rollback)
                lines.append("LogTemp: Display: EWA_TEST PASS waypoint=0 phase=3")
            log = folder / (stage + ".log")
            log.write_text("\n".join(lines))
            return log

        with patch.object(update.build, "stage", side_effect=game):
            report = update.run_case({"executable": "old"}, {"executable": "new"}, self.root, self.root, "en", False)
        self.assertEqual([exe for _, exe, _ in calls], ["old", "old", "new", "old"])
        self.assertEqual({profile for _, _, profile in calls}, {report["profile"]})
        return report

    def test_same_profile_through_old_new_old(self):
        report = self.quiet_run()
        self.assertNotEqual(report["checkpoint_sha256"], report["completed_sha256"])
        self.assertEqual(report["completed_sha256"], report["rollback_sha256"])

    def test_matching_runtime_language_alone_does_not_prove_preference_load(self):
        with self.assertRaisesRegex(RuntimeError, "game user settings"):
            self.quiet_run(stored_source=False)

    def test_completion_must_change_slot(self):
        with self.assertRaisesRegex(RuntimeError, "checkpoint unchanged"):
            self.quiet_run(complete=b"checkpoint")

    def test_rollback_must_preserve_slot(self):
        with self.assertRaisesRegex(RuntimeError, "Rollback changed"):
            self.quiet_run(rollback=b"different")


if __name__ == "__main__":
    unittest.main()
