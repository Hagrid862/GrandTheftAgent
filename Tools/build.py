#!/usr/bin/env python3
"""Build the macOS package and exercise its maps in packaged processes."""
import argparse
import datetime
import fcntl
import hashlib
import json
import os
import plistlib
from port_package_log import check_content
import shutil
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time
import uuid

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "GrandTheftAgent.uproject"
ENGINE = Path(os.environ.get("UE_DIR", "/Users/Shared/Epic Games/UE_5.9")) / "Engine"
BATCH = ENGINE / "Build/BatchFiles"
PACKAGED_QA_RUNTIME_FLAGS = ("-LLM",)

def git(*args):
    return subprocess.check_output(["git", "-C", ROOT, *args], text=True).strip()

def packaged_qa_command(executable, *arguments):
    return [executable, *PACKAGED_QA_RUNTIME_FLAGS, *arguments]

def stop(process):
    # A launcher can exit before a child that ignores TERM. Signal the whole
    # group again even when wait() has already reaped the launcher.
    def signal_group(sig):
        for retry in range(10):
            try:
                os.killpg(process.pid, sig)
                return
            except ProcessLookupError:
                return
            except PermissionError:
                # Darwin can briefly return EPERM for a group of exiting zombies.
                if retry == 9:
                    raise
                time.sleep(.05)
    signal_group(signal.SIGTERM)
    try:
        process.wait(timeout=3)
    except subprocess.TimeoutExpired:
        pass
    signal_group(signal.SIGKILL)
    process.wait(timeout=5)

def stage(name, command, folder, env, timeout, marker=None, expected_missing=None):
    print(name, flush=True)
    log = folder / (name + ".log")
    started = time.monotonic()
    report = {"status": "failed", "timeout_seconds": timeout}
    try:
        with log.open("wb") as stream:
            process = subprocess.Popen(command, cwd=ROOT, env=env, stdout=stream, stderr=subprocess.STDOUT,
                                       start_new_session=True)
            try:
                code = process.wait(timeout=timeout)
            except BaseException:
                stop(process)
                raise
        report["exit_code"] = code
        packaged_game = Path(command[0]).name == "GrandTheftAgent"
        output = log.read_text(errors="replace") if marker or packaged_game else ""
        if packaged_game:
            check_content(log, output, expected_missing)
            if expected_missing:
                report["rejected_asset"] = expected_missing
        if code or (marker and marker not in output):
            raise RuntimeError(f"{name} failed ({code}). See {log}")
        report["status"] = "passed"
        return log
    except KeyboardInterrupt:
        report["status"] = "interrupted"
        raise
    except subprocess.TimeoutExpired:
        report["status"] = "timed-out"
        raise
    finally:
        report["seconds"] = round(time.monotonic() - started, 3)
        (folder / (name + ".stage.json")).write_text(json.dumps(report) + "\n")


def check_package(executable, folder, env, drive_test):
    common = packaged_qa_command(executable, "-RenderOffScreen", "-windowed", "-ResX=1280", "-ResY=800",
                                 "-unattended", "-nosplash", "-nosound", "-stdout", "-FullStdOutLogOutput")
    stage("startup", common + ["-ExecCmds=quit"], folder, env, 180,
          "Bringing World /Game/Port/L_Quayside.L_Quayside up for play")
    if not drive_test:
        return
    info = plistlib.loads((executable.parents[1] / "Info.plist").read_bytes())
    # Keep required evidence outside purgeable Caches until the run copies it.
    evidence_root = Path.home() / "Library/Containers" / info["CFBundleIdentifier"] / "Data/Documents"
    evidence_root.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="PortMissing-", dir=evidence_root) as temp:
        missing = "/Game/Port/L_GroblaObjectives_Missing"
        capture = Path(temp)
        settings = [f'-UserDir="{capture}/profile"', f'-GameUserSettingsINI="{capture}/GameUserSettings.ini"']
        stage("missing-district", common + settings + ["-language=en", "-PortDriveTest", "-PortMissingObjectiveTest",
              "-UseFixedTimeStep", "-FPS=60"], folder, env, 240,
              "PORT_MISSING_DEPENDENCY PASS observed=engine-failure", expected_missing=missing)
    expected = ["01-korda", "02-drive", "03-ledger", "04-garage", "05-broadcast", "06-address", "07-receipt", "08-bridges"]
    for language in ("en", "pl"):
        output = folder if language == "en" else folder / "pl"
        output.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="PortQA-", dir=evidence_root) as temp:
            capture = Path(temp)
            previous = "pl" if language == "en" else "en"
            prefs = capture / "GameUserSettings.ini"
            prefs.write_text(f"[/Script/Engine.GameUserSettings]\nVersion=5\n\n[Internationalization]\nLanguage={previous}\n")
            settings = [f'-UserDir="{capture}/profile"', f'-GameUserSettingsINI="{prefs}"']
            try:
                stage("previous-language", common + settings + ["-ExecCmds=quit"], output, env, 180,
                      f"PORT language={previous}")
                drive_log = stage("drive", common + settings + [f"-language={language}", "-PortDriveTest",
                                  "-UseFixedTimeStep", "-FPS=60", f'-PortScreens="{capture}"'],
                                  output, env, 420, "PORT_STORY_TEST PASS")
                if "PORT_VAN_EXIT PASS" not in drive_log.read_text(errors="replace"):
                    raise RuntimeError(f"Missing packaged van exit check: {drive_log}")
                stage("saved-language", common + settings + ["-ExecCmds=quit"], output, env, 180,
                      f"PORT language={language}")
            finally:
                for picture in capture.glob("*.png"):
                    shutil.copyfile(picture, output / picture.name)
        for name in expected:
            screenshot = output / (name + ".png")
            if not screenshot.is_file() or screenshot.stat().st_size == 0:
                raise RuntimeError(f"Missing packaged screenshot: {screenshot}")


def check_ewa(executable, folder, env):
    info = plistlib.loads((executable.parents[1] / "Info.plist").read_bytes())
    cache = Path.home() / "Library/Containers" / info["CFBundleIdentifier"] / "Data/Library/Caches"
    cache.mkdir(parents=True, exist_ok=True)
    common = packaged_qa_command(executable, "-game", "-RenderOffScreen", "-windowed", "-ResX=1280", "-ResY=800",
                                 "-unattended", "-nosplash", "-nosound", "-stdout",
                                 "-FullStdOutLogOutput", "-UseFixedTimeStep", "-FPS=60")
    profiles = {}
    cases = [(language, choice, None) for language in ("en", "pl") for choice in ("quiet", "speak")]
    cases.extend((("en", "quiet", "-EwaMoveAnchors"), ("en", "speak", "-EwaReplaceBoard"),
                  ("pl", "speak", "-EwaRemoveBoard"), ("en", "quiet", "-EwaReuseBoardId")))
    for language, choice, variant in cases:
        case_id = f"{language}/{choice}"
        if variant:
            case_id += "/" + variant.removeprefix("-Ewa")
        output = folder / "ewa" / case_id
        output.mkdir(parents=True, exist_ok=True)
        profile = uuid.uuid4().hex
        profiles[case_id] = profile
        with tempfile.TemporaryDirectory(prefix="EwaQA-", dir=cache) as temp:
            capture = Path(temp)
            prefs = capture / "GameUserSettings.ini"
            prefs.write_text(f"[/Script/Engine.GameUserSettings]\nVersion=5\n\n[Internationalization]\nLanguage={language}\n")
            settings = [f'-UserDir="{capture}/profile"', f'-GameUserSettingsINI="{prefs}"',
                        f"-language={language}", "-EwaTest", f"-EwaTestProfile={profile}"]
            branch = ["-EwaMic"] if choice == "speak" else []
            checkpoint = "Bakery" if choice == "quiet" or variant == "-EwaRemoveBoard" else "Return"
            suffix = language + "-" + choice
            direct = common + ["-map=/Game/Port/L_Rehearsal"] + settings + branch + ([variant] if variant else [])
            start = stage("ewa-" + suffix, common + settings + branch + ["-EwaEntryTest", f"-EwaPauseAt={checkpoint}"],
                          output, env, 240, f"EWA_TEST CHECKPOINT_PASS target={checkpoint}")
            continued = stage("ewa-active-" + suffix, direct + [f"-EwaContinueFrom={checkpoint}"],
                              output, env, 240, "EWA_TEST PASS waypoint=10 phase=3")
            if f"EWA_TEST RECOVERY_PASS source={checkpoint}" not in continued.read_text(errors="replace"):
                raise RuntimeError(f"Active checkpoint did not recover: {continued}")
            finished = stage("ewa-resume-" + suffix, direct + ["-EwaResume"], output, env, 120,
                             "EWA_TEST PASS waypoint=0 phase=3")
            for log in (start, continued, finished):
                if f"PORT language={language}" not in log.read_text(errors="replace"):
                    raise RuntimeError(f"Expected {language} in {log}")
            entry_log = start.read_text(errors="replace")
            if "EWA_ENTRY_Q SENT from=/Game/Port/L_Quayside" not in entry_log:
                raise RuntimeError(f"{language}/{choice} did not enter Ewa's episode with Q")
            for picture in capture.glob("*.png"):
                shutil.copyfile(picture, output / picture.name)
    if len(set(profiles.values())) != len(cases):
        raise RuntimeError("Ewa QA profile IDs must be unique")
    return profiles


def check_ewa_bus_yield(executable, folder, env):
    info = plistlib.loads((executable.parents[1] / "Info.plist").read_bytes())
    cache = Path.home() / "Library/Containers" / info["CFBundleIdentifier"] / "Data/Library/Caches"
    cache.mkdir(parents=True, exist_ok=True)
    common = packaged_qa_command(executable, "-game", "-RenderOffScreen", "-windowed", "-ResX=1280", "-ResY=800",
                                 "-unattended", "-nosplash", "-nosound", "-stdout",
                                 "-FullStdOutLogOutput", "-UseFixedTimeStep", "-FPS=60")
    profiles = {}
    for stop, variant in (("route", None), ("shelter", "-EwaRemoveBoard")):
        output = folder / "ewa-bus-yield" / stop
        output.mkdir(parents=True, exist_ok=True)
        profile = uuid.uuid4().hex
        profiles[stop] = profile
        with tempfile.TemporaryDirectory(prefix="EwaBusQA-", dir=cache) as temp:
            capture = Path(temp)
            prefs = capture / "GameUserSettings.ini"
            prefs.write_text("[/Script/Engine.GameUserSettings]\nVersion=5\n\n[Internationalization]\nLanguage=en\n")
            settings = [f'-UserDir="{capture}/profile"', f'-GameUserSettingsINI="{prefs}"', "-language=en",
                        "-EwaTest", f"-EwaTestProfile={profile}"]
            command = common + ["-map=/Game/Port/L_Rehearsal"] + settings + ([variant] if variant else []) + [
                "-EwaBusYieldTest"]
            trip = stage(f"ewa-bus-yield-{stop}", command, output, env, 420,
                         f"EWA_TEST BUS_YIELD_PASS stop={stop} waited=1 resumed=1 parked_blocked=1 junction=1 barrier=1")
            evidence = trip.read_text(errors="replace")
            for marker in ("EWA_TEST BUS_WAIT blocker=ewa ", f"EWA_TEST BUS_BRANCH stop={stop} ",
                           "EWA_TEST BUS_WAIT blocker=barrier ", "EWA_TEST PASS waypoint=10 phase=3"):
                if marker not in evidence:
                    raise RuntimeError(f"Missing {marker!r} in {trip}")
            stage(f"ewa-bus-replay-{stop}", command + ["-EwaResume"], output, env, 120,
                  f"EWA_TEST BUS_REPLAY_PASS stop={stop}")
    if len(set(profiles.values())) != 2:
        raise RuntimeError("Ewa bus-yield checks need separate isolated QA profiles")
    return profiles


def check_district_edits(recipe, folder, env):
    maps = {zone: ROOT / "Content/Port" / name for zone,name in
            (("port","L_Quayside.umap"),("grobla","L_Grobla.umap"))}
    def hashes():
        return {zone:hashlib.sha256(path.read_bytes()).hexdigest() for zone,path in maps.items()}
    original = hashes()
    trial = [f"-script={ROOT}/Tools/district_trial.py" if str(arg).startswith("-script=") else arg for arg in recipe]
    with tempfile.TemporaryDirectory(prefix="glebia-map-copies-") as tmp:
        for path in maps.values():
            shutil.copyfile(path, Path(tmp)/path.name)
        for zone in maps:
            try:
                stage("edit-"+zone, trial, folder, {**env, "PORT_DISTRICT_TRIAL":zone}, 300, "DISTRICT_EDIT_VERIFIED")
                modified = {key for key, digest in hashes().items() if digest != original[key]}
                if modified != {zone}:
                    raise RuntimeError(f"Editing {zone} changed {modified}")
            finally:
                for path in maps.values():
                    shutil.copyfile(Path(tmp)/path.name, path)
        assert hashes() == original


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", action="store_true", help="test independent district edits and measure two real-time drives")
    parser.add_argument("--district-profile", action="store_true", help="measure repeated streamed district crossings during an active appeal")
    parser.add_argument("--prepare", action="store_true", help="build editor and regenerate/reopen the level only")
    parser.add_argument("--drive-test", action="store_true", help="play the crime episode through both endings and restart")
    parser.add_argument("--ewa-test", action="store_true", help="exercise Ewa's packaged episode in English and Polish, both choices and saved resume")
    parser.add_argument("--ewa-bus-yield-test", action="store_true", help="drive both route-six branches, yield to Ewa and a barrier, then check parked collision and replay")
    parser.add_argument("--cold", action="store_true", help="use a new isolated Unreal derived data cache")
    parser.add_argument("--artifacts", type=Path, default=ROOT / "Artifacts")
    args = parser.parse_args()
    args.artifacts.mkdir(parents=True, exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S-")
    folder = Path(tempfile.mkdtemp(prefix=stamp, dir=args.artifacts.resolve()))
    print(folder, flush=True)
    # The editor and cooker write to Content/Port and Saved in this checkout.
    lock_path = ROOT / "Saved" / "port-build.lock"
    lock_path.parent.mkdir(exist_ok=True)
    lock = lock_path.open("a")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        print("Another build is using this checkout.", file=sys.stderr)
        return 1
    env = dict(os.environ)
    env.setdefault("DEVELOPER_DIR", "/Applications/Xcode.app/Contents/Developer")
    version = json.loads((ENGINE / "Build/Build.version").read_text())
    record = dict(revision=git("rev-parse","HEAD"), changes=git("status","--short"), engine=version,
                  platform="Mac", configuration="Development", status="running")
    record["arguments"] = sys.argv[1:]
    record["packaged_qa_runtime_flags"] = list(PACKAGED_QA_RUNTIME_FLAGS)
    record["packaged_qa_llm_tracking_requested"] = "enabled via -LLM"
    record["packaged_qa_llm_tracking_observation"] = "see packaged stage logs"
    record["skipped"] = {}
    for name, enabled in (("Waterline gameplay", args.drive_test), ("Ewa gameplay", args.ewa_test),
                          ("Ewa bus yielding", args.ewa_bus_yield_test),
                          ("save compatibility", args.ewa_test), ("bridge performance", args.profile),
                          ("district performance", args.district_profile)):
        if args.prepare or not enabled:
            record["skipped"][name] = "editor preparation only" if args.prepare else "option not selected"
    if args.prepare:
        record["skipped"]["game package"] = "editor preparation only"
    manifest = folder / "result.json"
    manifest.write_text(json.dumps(record, indent=2))
    editor = ENGINE / "Binaries/Mac/UnrealEditor-Cmd"
    try:
        stage("mission-data", [sys.executable, ROOT / "Tools/port_data.py"], folder, env, 30, "PORT_DATA PASS")
        stage("editor", [BATCH / "Mac/Build.sh", "GrandTheftAgentEditor", "Mac", "Development",
                         f"-Project={PROJECT}", "-NoUBA", "-WaitMutex"], folder, env, 1200)
        if args.ewa_test and not args.prepare:
            stage("save-format", [sys.executable, ROOT / "Tools/check_rehearsal_saves.py", "--engine", ENGINE.parent],
                  folder, env, 1500, "PASS: GrandTheftAgent.RehearsalSave.DiskCompatibility")
            hud_test = "GrandTheftAgent.RehearsalHUD.RenderedText"
            stage("ewa-hud-layout", [editor, PROJECT, "-RenderOffScreen", "-unattended", "-nosplash", "-nosound",
                  "-nop4", "-stdout", "-FullStdOutLogOutput", f"-UserDir={folder}/hud-settings",
                  f"-ExecCmds=Automation RunTests {hud_test};Quit"], folder, env, 600,
                  f"Test Completed. Result={{Success}} Name={{RenderedText}} Path={{{hud_test}}}")
        recipe = [editor, PROJECT, "-run=pythonscript", f"-script={ROOT}/Tools/port_map.py",
                  "-AllowCommandletRendering", "-RenderOffScreen", "-unattended", "-nop4", "-nosplash", "-stdout", "-FullStdOutLogOutput"]
        session_args = [f"-UserDir={folder}/settings"]
        ddc = f"-DDC=(ZenLocal(Sandbox=Port{folder.name.replace('-', '')}))" if args.cold else ""
        if ddc:
            session_args.append(ddc)
        recipe.extend(session_args)
        stage("create-map", recipe, folder, {**env, "PORT_MAP_VERIFY":"0"}, 600, "PORT_MAP_CREATED")
        # Reopening only checks actors and tags and needs no GPU.
        check_recipe = [arg for arg in recipe if arg not in ("-AllowCommandletRendering", "-RenderOffScreen")]
        stage("reopen-map", check_recipe + ["-NullRHI"], folder, {**env, "PORT_MAP_VERIFY":"1"}, 600, "PORT_MAP_VERIFIED")
        if args.profile:
            check_district_edits(check_recipe + ["-NullRHI"], folder, env)
        if not args.prepare:
            archive = folder / "package"
            # UAT parses additional cooker options a second time. A temporary
            # path without spaces keeps user settings isolated through that parse.
            with tempfile.TemporaryDirectory(prefix="port-cook-", dir="/private/tmp") as settings:
                cook_options = f"-UserDir={settings} {ddc}".strip()
                stage("package", [BATCH / "RunUAT.sh", "-WaitForUATMutex", "BuildCookRun",
                    f"-project={PROJECT}", "-platform=Mac", "-clientconfig=Development",
                    "-build", "-cook", "-stage", "-pak", "-package", "-archive",
                    f"-archivedirectory={archive}", f"-stagingdirectory={folder}/stage",
                    f"-AdditionalCookerOptions={cook_options}", "-unattended", "-noP4",
                    "-ubtargs=-NoUBA"], folder, env, 3000)
            matches = list(archive.rglob("GrandTheftAgent.app/Contents/MacOS/GrandTheftAgent"))
            if len(matches) != 1:
                raise RuntimeError(f"Expected one executable in {archive}, found {len(matches)}")
            executable = matches[0]
            record["app"] = str(executable.parents[2])
            check_package(executable, folder, env, args.drive_test)
            if args.ewa_test:
                record["ewa_profiles"] = check_ewa(executable, folder, env)
            if args.ewa_bus_yield_test:
                record["ewa_bus_yield_profiles"] = check_ewa_bus_yield(executable, folder, env)
            if args.profile:
                stage("bridge-profile", packaged_qa_command(executable, "-PortBridgeProfile", "-windowed",
                      "-ResX=1280", "-ResY=800", "-RenderOffScreen", "-NoVSync", "-ExecCmds=t.MaxFPS 0",
                      "-unattended", "-nosound", "-stdout", "-FullStdOutLogOutput"),
                      folder, env, 180, "GROBLA_PROFILE PASS")
            if args.district_profile:
                for run in (1, 2):
                    stage(f"district-profile-{run}", packaged_qa_command(executable, "-PortDistrictProfile",
                          "-windowed", "-ResX=1280", "-ResY=800", "-RenderOffScreen", "-NoVSync",
                          "-ExecCmds=t.MaxFPS 0", "-unattended", "-nosound", "-stdout", "-FullStdOutLogOutput"),
                          folder, env, 600, "DISTRICT_PROFILE PASS")
        record["status"] = "passed"
    except KeyboardInterrupt:
        record.update(status="interrupted", error="Build interrupted")
        return 130
    except subprocess.TimeoutExpired as exc:
        record.update(status="timed-out", error=str(exc))
        return 1
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as exc:
        record.update(status="failed", error=str(exc))
        return 1
    finally:
        manifest.write_text(json.dumps(record, indent=2) + "\n")
        print(manifest.read_text(), flush=True)
    return 0

if __name__ == "__main__":
    def interrupt_build(_signal, _frame):
        raise KeyboardInterrupt

    signal.signal(signal.SIGTERM, interrupt_build)
    sys.exit(main())
