#!/usr/bin/env python3
"""Check Ewa progress and language across two local Mac Development packages and rollback."""

import argparse
import configparser
import json
import os
from pathlib import Path
import plistlib
import re
import subprocess
import sys
import tempfile
import uuid
from xml.parsers.expat import ExpatError

import build
from check_district_continuity import app_identity, sha256_file


def package(app):
    app = app.resolve()
    if app.suffix != ".app" or not app.is_dir():
        raise ValueError(f"Expected a packaged Mac .app directory: {app}")
    info = plistlib.loads((app / "Contents/Info.plist").read_bytes())
    bundle_id = info.get("CFBundleIdentifier") if isinstance(info, dict) else None
    if not isinstance(bundle_id, str) or not re.fullmatch(r"[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)+", bundle_id):
        raise ValueError(f"Invalid CFBundleIdentifier in {app}")
    exe = app / "Contents/MacOS/GrandTheftAgent"
    pak = app / "Contents/UE/GrandTheftAgent/Content/Paks/GrandTheftAgent-Mac.pak"
    if (info.get("CFBundleExecutable") != exe.name or not exe.is_file() or
            not os.access(exe, os.X_OK) or not pak.is_file() or not pak.stat().st_size):
        raise ValueError(f"Expected the packaged GrandTheftAgent Development executable and cooked content in {app}")
    kind = subprocess.check_output(["/usr/bin/file", "-b", exe], text=True)
    if "Mach-O" not in kind or "executable" not in kind:
        raise ValueError(f"Expected a Mach-O executable in {app}")
    return {"app": str(app), "executable": str(exe), "executable_sha256": sha256_file(exe),
            "package_sha256": app_identity(app),
            "bundle_id": bundle_id, "bundle_version": info.get("CFBundleVersion")}


def package_pair(old_app, new_app):
    old, new = package(old_app), package(new_app)
    if old["bundle_id"] != new["bundle_id"]:
        raise ValueError("Both apps must have the same bundle identifier")
    if old["package_sha256"] == new["package_sha256"]:
        raise ValueError("Old and new packages are identical")
    return old, new


def saved_language(prefs):
    config = configparser.ConfigParser(interpolation=None)
    with prefs.open(encoding="utf-8-sig") as file:
        config.read_file(file)
    return config.get("Internationalization", "Language", fallback=None)


def run_case(old, new, root, output, language, mic):
    profile = uuid.uuid4().hex
    user_dir = root / "profile"
    prefs = root / "GameUserSettings.ini"
    prefs.write_text("[/Script/Engine.GameUserSettings]\nVersion=5\n")
    slot = user_dir / "Saved/SaveGames/QA" / f"Ewa-{profile.upper()}.sav"
    choice, checkpoint, phase = ("Speak", "Return", 2) if mic else ("Quiet", "Bakery", 1)
    starting_language = "en" if language == "pl" else "pl"
    common = ["-game", "-RenderOffScreen", "-windowed", "-ResX=1280", "-ResY=800", "-unattended", "-nosplash",
              "-nosound", "-stdout", "-FullStdOutLogOutput", "-UseFixedTimeStep", "-FPS=60",
              f'-UserDir="{user_dir}"', f'-GameUserSettingsINI="{prefs}"', "-EwaTest", f"-EwaTestProfile={profile}"]

    def launch(name, app, flags, markers, *, select=False):
        command = build.packaged_qa_command(app["executable"], *common, *flags)
        path = build.stage(name, command, output, os.environ, 240)
        lines = path.read_text(errors="replace").splitlines()
        observed = starting_language if select else language
        expected = ["LogInit: Build Configuration: Development", f"LogTemp: Display: PORT language={observed}",
                    *(f"LogTemp: Display: {marker}" for marker in markers)]
        if not select:
            expected.append(f"LogInit: Overriding language with game user settings language configuration option ({language}).")
        for line in expected:
            if not any(row.endswith(line) for row in lines):
                raise RuntimeError(f"Missing '{line}' in {path}")
        stored = saved_language(prefs)
        if stored != language:
            raise RuntimeError(f"{name} stored language {stored!r}, expected {language!r}. See {path}")

    # PortDriveTest presses L on frame 12 and again on 30. Quit between the two
    # presses at 60 fixed ticks/s. Only this setup process gets a language override.
    launch("old-select-language", old, [f"-language={starting_language}", "-PortDriveTest", "-seconds=0.25"],
           [], select=True)
    branch = ["-EwaMic"] if mic else []
    direct = ["-map=/Game/Port/L_Rehearsal", *branch]
    launch("old-checkpoint", old, [*branch, "-EwaEntryTest", f"-EwaPauseAt={checkpoint}"],
           ["EWA_ENTRY_Q SENT from=/Game/Port/L_Quayside",
            f"EWA_TEST CHECKPOINT_PASS target={checkpoint} phase={phase} choice={choice} saved=1"])
    checkpoint_hash = sha256_file(slot)
    launch("new-complete", new, [*direct, f"-EwaContinueFrom={checkpoint}"],
           [f"EWA_TEST RECOVERY_PASS source={checkpoint} phase={phase} choice={choice} actors=restored",
            "EWA_TEST PASS waypoint=10 phase=3"])
    completed_hash = sha256_file(slot)
    if completed_hash == checkpoint_hash:
        raise RuntimeError(f"The new package left the checkpoint unchanged in {slot.name}")
    launch("old-rollback", old, [*direct, "-EwaResume"], ["EWA_TEST PASS waypoint=0 phase=3"])
    rollback_hash = sha256_file(slot)
    if rollback_hash != completed_hash:
        raise RuntimeError(f"Rollback changed the completed save in {slot.name}")
    return {"profile": profile, "slot": str(slot.relative_to(user_dir)), "language": language, "choice": choice,
            "checkpoint": checkpoint, "checkpoint_sha256": checkpoint_hash, "completed_sha256": completed_hash,
            "rollback_sha256": rollback_hash}


def main():
    parser = argparse.ArgumentParser(description=__doc__, epilog="Local Development evidence only. "
                                     "Store delivery and Shipping compatibility require separate runs.")
    parser.add_argument("old_app", type=Path, help="previous packaged .app")
    parser.add_argument("new_app", type=Path, help="candidate packaged .app")
    parser.add_argument("--artifacts", type=Path, default=build.ROOT / "Artifacts",
                        help="parent directory for a fresh run's logs and result.json")
    args = parser.parse_args()
    try:
        old, new = package_pair(args.old_app, args.new_app)
    except (ValueError, OSError, ExpatError, subprocess.CalledProcessError) as error:
        parser.error(str(error))
    cache = Path.home() / "Library/Containers" / old["bundle_id"] / "Data/Library/Caches"
    cache.mkdir(parents=True, exist_ok=True)
    args.artifacts.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="package-update-", dir=args.artifacts.resolve()))
    print(output, flush=True)
    report = {"scope": "local Mac Development packages", "status": "failed", "old": old, "new": new, "cases": {}}
    try:
        for language, mic in (("en", False), ("pl", True)):
            logs = output / language
            logs.mkdir()
            with tempfile.TemporaryDirectory(prefix="EwaUpdate-", dir=cache) as profile_dir:
                report["cases"][language] = run_case(old, new, Path(profile_dir), logs, language, mic)
        report["status"] = "passed"
    except (RuntimeError, OSError, configparser.Error, subprocess.TimeoutExpired) as error:
        report["error"] = str(error)
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    finally:
        (output / "result.json").write_text(json.dumps(report, indent=2) + "\n")
    print("PASS: local Mac Development upgrade and rollback for English/Quiet and Polish/Speak")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
