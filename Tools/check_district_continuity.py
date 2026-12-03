#!/usr/bin/env python3
"""Run packaged district media or Ewa bridge continuity QA."""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import plistlib
import re
import sys
import tempfile
import time
import uuid
import wave

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent
sys.path.insert(0, str(TOOLS))
import build

WAV_DURATION_TOLERANCE_SECONDS = 0.25


def wav_properties(path):
    with wave.open(str(path), "rb") as reader:
        channels = reader.getnchannels()
        sample_rate = reader.getframerate()
        sample_width = reader.getsampwidth()
        frames = reader.getnframes()
        compression = reader.getcomptype()
        nonzero = False
        sample_data_bytes = 0
        while True:
            samples = reader.readframes(262144)
            if not samples:
                break
            sample_data_bytes += len(samples)
            nonzero |= any(samples)
    expected_data_bytes = frames * channels * sample_width
    if (compression != "NONE" or channels != 2 or frames <= 0 or sample_rate <= 0 or sample_width <= 0 or
            sample_data_bytes != expected_data_bytes):
        raise ValueError(f"Expected nonempty stereo PCM WAV: {path}")
    duration = frames / sample_rate
    return {"channels": channels, "sample_rate": sample_rate, "sample_width_bytes": sample_width,
            "sample_frames": frames, "sample_data_bytes": sample_data_bytes,
            "duration_seconds": duration, "nonzero_samples": nonzero}

def sha256_file(path):
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def app_identity(app):
    digest = hashlib.sha256()
    for path in sorted(app.rglob("*")):
        relative = path.relative_to(app).as_posix().encode("utf-8")
        digest.update(len(relative).to_bytes(8, "big"))
        digest.update(relative)
        if path.is_symlink():
            target = os.readlink(path).encode("utf-8")
            digest.update(b"L" + len(target).to_bytes(8, "big") + target)
        elif path.is_file():
            digest.update(b"F")
            with path.open("rb") as source:
                for block in iter(lambda: source.read(1024 * 1024), b""):
                    digest.update(block)
    return digest.hexdigest()


def app_details(app):
    if not app.is_dir() or app.suffix != ".app":
        raise ValueError(f"Expected a packaged .app directory: {app}")
    info_path = app / "Contents/Info.plist"
    info = plistlib.loads(info_path.read_bytes())
    bundle_id = info.get("CFBundleIdentifier", "")
    if not re.fullmatch(r"[A-Za-z0-9.-]+", bundle_id):
        raise ValueError(f"Invalid CFBundleIdentifier in {info_path}")
    executable = app / "Contents/MacOS/GrandTheftAgent"
    if not executable.is_file():
        raise ValueError(f"Missing packaged executable: {executable}")
    data = Path.home() / "Library/Containers" / bundle_id / "Data"
    return executable, data, data / "Library/Caches", bundle_id


def isolated_settings(capture):
    prefs = capture / "GameUserSettings.ini"
    prefs.write_text("[/Script/Engine.GameUserSettings]\nVersion=5\n\n[Internationalization]\nLanguage=en\n")
    return [f'-UserDir="{capture / "profile"}"', f'-GameUserSettingsINI="{prefs}"']


def media_evidence(log, capture, run_folder, container_data, launch_time_ns):
    text = log.read_text(errors="replace") if log.is_file() else ""
    run_ids = re.findall(r"DISTRICT_MEDIA (?:STARTUP|COMPLETE) run=([0-9A-Fa-f]{32})", text)
    run_id = run_ids[-1] if run_ids else ""
    backend_entries = []
    device_labels = []
    for line in text.splitlines():
        backend_match = re.search(
            r"(?:Audio Mixer Platform API:|Initializing audio mixer using platform API:)\s*['\"]?([^'\"]*)['\"]?\s*$",
            line, re.IGNORECASE)
        if backend_match:
            backend_entries.append({"backend": backend_match.group(1).strip() or "unknown", "line": line.strip()})
        device_match = re.search(r"Using Audio Hardware Device(.*)$", line, re.IGNORECASE)
        if device_match:
            device_labels.append(device_match.group(1).strip() or "unknown")
    mac_apis = {"audiounit", "coreaudio"}
    has_supported_mac_api = any(entry["backend"].casefold() in mac_apis for entry in backend_entries)
    offline_lines = []
    if has_supported_mac_api:
        offline_lines = [line for line in text.splitlines() if re.search(
            r"NonRealtimeAudioRenderer|-NonRealtimeAudio\b|-DeterministicAudio\b|"
            r"\b(?:non.?realtime|deterministic)\s+audio\s+(?:device|renderer|render mode)\b|"
            r"\baudio\s+(?:device|renderer|render mode)\b.{0,50}\b(?:non.?realtime|deterministic)\b",
            line, re.IGNORECASE)]
    evidence = {
        "run_id": run_id,
        "artifacts": [],
        "errors": [],
        "audio_backend_evidence": backend_entries,
        "audio_backend_observed": backend_entries[-1]["backend"] if backend_entries else "unknown",
        "audio_device_label": device_labels[-1] if device_labels else "unknown",
        "audio_device_label_note": "engine log label only; hardware output is unverified",
        "audio_mode_observed": "offline" if offline_lines else "unknown",
        "offline_mode_check": "checked" if has_supported_mac_api else "skipped: no supported macOS audio backend observed",
    }
    if offline_lines:
        evidence["errors"].append("Offline audio mode reported: " + " | ".join(offline_lines))
    if not run_id:
        evidence["errors"].append("No DISTRICT_MEDIA run ID was logged")
        return evidence

    cache_dir = (container_data / "Library/Caches").resolve()
    screen_dir = (capture / "screens").resolve()
    if not screen_dir.is_relative_to(cache_dir):
        evidence["errors"].append("PortScreens is outside the app container Caches directory")
        return evidence

    audio_dirs = re.findall(r"DISTRICT_MEDIA STARTUP .* audio_dir=(.*)$", text, re.MULTILINE)
    stops = re.findall(r"DISTRICT_MEDIA AUDIO_STOP run=([0-9A-Fa-f]{32}) window=(drive|walk_return) .* file=(.*)$",
                       text, re.MULTILINE)
    elapsed = {window: float(seconds) for logged_run, window, seconds in re.findall(
        r"DISTRICT_MEDIA WINDOW_STOP run=([0-9A-Fa-f]{32}) window=(drive|walk_return) elapsed_s=([0-9.]+)", text)
        if logged_run == run_id}
    expected_names = {"drive": f"PortDistrictMedia_{run_id}_cycle0_drive.wav",
                      "walk_return": f"PortDistrictMedia_{run_id}_cycle0_walk_return.wav"}
    if audio_dirs:
        audio_dir = Path(audio_dirs[-1]).resolve()
        profile_dir = (capture / "profile").resolve()
        expected_audio_dir = (profile_dir / "Saved/BouncedWavFiles").resolve()
        if audio_dir != expected_audio_dir or not audio_dir.is_relative_to(profile_dir):
            evidence["errors"].append("Logged master audio directory is outside this run's isolated profile")
        else:
            found = {}
            for logged_run, window, raw_path in stops:
                source = Path(raw_path).resolve()
                if logged_run != run_id or source.name != expected_names[window] or source.parent != audio_dir:
                    evidence["errors"].append(f"Rejected unexpected master audio path: {raw_path}")
                    continue
                if not source.is_file():
                    evidence["errors"].append(f"Master audio file is missing: {source}")
                    continue
                if source.stat().st_mtime_ns < launch_time_ns - 1_000_000_000:
                    evidence["errors"].append(f"Master audio predates this run: {source}")
                    continue
                found[window] = source
            audio_output = run_folder / "media/audio"
            for window, source in found.items():
                audio_output.mkdir(parents=True, exist_ok=True)
                target = audio_output / expected_names[window]
                target.write_bytes(source.read_bytes())
                try:
                    wav = wav_properties(target)
                    game_elapsed = elapsed.get(window)
                    if game_elapsed is None:
                        evidence["errors"].append(f"Game did not log elapsed time for {window}")
                    else:
                        difference = abs(wav["duration_seconds"] - game_elapsed)
                        wav["game_elapsed_seconds"] = game_elapsed
                        wav["duration_error_seconds"] = difference
                        if difference > WAV_DURATION_TOLERANCE_SECONDS:
                            evidence["errors"].append(
                                f"{window} WAV duration differs from game time by {difference:.3f}s "
                                f"(limit {WAV_DURATION_TOLERANCE_SECONDS:.2f}s)")
                    if not wav["nonzero_samples"]:
                        evidence["errors"].append(f"{window} WAV contains only zero-valued PCM samples")
                except (OSError, EOFError, wave.Error, ValueError) as exc:
                    wav = {"verification_error": str(exc)}
                    evidence["errors"].append(f"Invalid {window} WAV: {exc}")
                evidence["artifacts"].append({"kind": "master-wav", "window": window,
                                              "path": str(target.relative_to(run_folder)),
                                              "bytes": target.stat().st_size, "sha256": sha256_file(target),
                                              **wav})
            if set(found) != {"drive", "walk_return"}:
                evidence["errors"].append("Expected one current-run master WAV for each window")
    else:
        evidence["errors"].append("No master audio directory was logged")

    screen_re = re.compile(rf"PortDistrictMedia_{run_id}_cycle0_(drive|walk_return)_\d{{2}}\.png")
    screen_output = run_folder / "media/screens"
    windows = set()
    for source in sorted(screen_dir.iterdir()):
        match = screen_re.fullmatch(source.name)
        if not match:
            continue
        if source.resolve().parent != screen_dir or not source.is_file():
            evidence["errors"].append(f"Rejected unexpected screenshot path: {source}")
            continue
        screen_output.mkdir(parents=True, exist_ok=True)
        target = screen_output / source.name
        target.write_bytes(source.read_bytes())
        window = match.group(1)
        windows.add(window)
        evidence["artifacts"].append({"kind": "game-viewport-png", "window": window,
                                      "path": str(target.relative_to(run_folder)), "bytes": target.stat().st_size,
                                      "sha256": sha256_file(target)})
    if windows != {"drive", "walk_return"}:
        evidence["errors"].append("Expected in-game frames for both media windows")
    return evidence


def run_media(executable, run_folder, env, cache, container_data):
    cache.mkdir(parents=True, exist_ok=True)
    report = {"status": "running", "timeout_seconds": 300,
              "audio_render_mode_requested": "realtime (offline audio flags omitted)",
              "app_volume_override": "au.DisableAppVolume=1 (process only)",
              "wav_duration_tolerance_seconds": WAV_DURATION_TOLERANCE_SECONDS}
    with tempfile.TemporaryDirectory(prefix="DistrictMediaQA-", dir=cache) as temp:
        capture = Path(temp)
        settings = isolated_settings(capture)
        screens = capture / "screens"
        screens.mkdir()
        command = [executable, "-PortDistrictProfile", "-PortDistrictMedia", "-LLM",
                   "-RenderOffScreen", "-NoVSync", "-windowed", "-ResX=1280", "-ResY=800",
                   "-ExecCmds=au.DisableAppVolume 1,t.MaxFPS 0", "-unattended", "-stdout",
                   "-FullStdOutLogOutput", *settings, f'-PortScreens="{screens}"']
        launch_time_ns = time.time_ns()
        log = run_folder / "district-media.log"
        failure = None
        try:
            log = build.stage("district-media", command, run_folder, env, 300,
                              "DISTRICT_MEDIA COMPLETE", None)
            text = log.read_text(errors="replace")
            if not re.search(r"DISTRICT_MEDIA COMPLETE run=[0-9A-Fa-f]{32} windows=drive,walk_return", text):
                raise RuntimeError(f"District media completion marker is incomplete: {log}")
        except Exception as exc:
            failure = exc
        try:
            report["media_evidence"] = media_evidence(log, capture, run_folder, container_data, launch_time_ns)
        except Exception as exc:
            report["media_evidence"] = {"run_id": "", "artifacts": [], "errors": [str(exc)]}
            if failure is None:
                failure = exc
        if report["media_evidence"]["errors"] and failure is None:
            failure = RuntimeError("District media evidence is incomplete; see result.json")
        report["status"] = "failed" if failure else "passed"
        if failure:
            report["error"] = str(failure)
    return report


def run_ewa(executable, run_folder, env, cache):
    cache.mkdir(parents=True, exist_ok=True)
    report = {"status": "running", "profiles": []}
    common = build.packaged_qa_command(executable, "-game", "-map=/Game/Port/L_Rehearsal", "-RenderOffScreen",
                                       "-windowed", "-ResX=1280", "-ResY=800", "-unattended", "-nosplash",
                                       "-nosound", "-stdout", "-FullStdOutLogOutput", "-UseFixedTimeStep", "-FPS=60")
    try:
        for name, checkpoint, mic in (("outbound-quiet", "Bakery", False), ("inbound-mic", "Return", True)):
            profile = uuid.uuid4().hex
            case_dir = run_folder / "ewa" / name
            case_dir.mkdir(parents=True)
            case = {"name": name, "checkpoint": checkpoint, "choice": "Speak" if mic else "Quiet",
                    "profile": profile, "stages": []}
            report["profiles"].append(case)
            with tempfile.TemporaryDirectory(prefix=f"DistrictEwaQA-{name}-", dir=cache) as temp:
                capture = Path(temp)
                settings = [*isolated_settings(capture), "-language=en", "-EwaTest", f"-EwaTestProfile={profile}"]
                branch = ["-EwaMic"] if mic else []
                direct = [*common, *settings, *branch]
                start_name = f"ewa-{name}-bridge"
                start_marker = f"EWA_TEST BRIDGE_CHECKPOINT step={checkpoint} choice={case['choice']} saved=1"
                start = build.stage(start_name, [*common, *settings, *branch, f"-EwaPauseOnBridge={checkpoint}"],
                                    case_dir, env, 300, start_marker)
                case["stages"].append(start_name)
                if not re.search(rf"{re.escape(start_marker)} position=-?\d+,-?\d+", start.read_text(errors="replace")):
                    raise RuntimeError(f"Missing bridge position evidence: {start}")

                active_name = f"ewa-{name}-continue"
                active = build.stage(active_name, [*direct, f"-EwaContinueFrom={checkpoint}"], case_dir, env, 300,
                                     "EWA_TEST PASS waypoint=10 phase=3")
                case["stages"].append(active_name)
                active_text = active.read_text(errors="replace")
                if f"EWA_TEST RECOVERY_PASS source={checkpoint}" not in active_text:
                    raise RuntimeError(f"Missing {checkpoint} recovery evidence: {active}")

                resume_name = f"ewa-{name}-resume"
                build.stage(resume_name, [*direct, "-EwaResume"], case_dir, env, 120,
                            "EWA_TEST PASS waypoint=0 phase=3")
                case["stages"].append(resume_name)
    except Exception as exc:
        report.update(status="failed", error=f"{type(exc).__name__}: {exc}")
        return report
    report["status"] = "passed"
    return report


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("app", type=Path, help="packaged GrandTheftAgent Development .app")
    parser.add_argument("--artifacts", required=True, type=Path, help="directory for a fresh QA run folder")
    parser.add_argument("--mode", choices=("media", "ewa"), required=True,
                        help="run district audio/screenshots or Ewa bridge continuity")
    args = parser.parse_args(argv)
    app = args.app.expanduser().resolve()
    artifacts = args.artifacts.expanduser().resolve()
    artifacts.mkdir(parents=True, exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S-")
    run_folder = Path(tempfile.mkdtemp(prefix=stamp, dir=artifacts))
    manifest = run_folder / "result.json"
    record = {"status": "running", "mode": args.mode, "app": str(app), "run_directory": str(run_folder),
              "started_at": datetime.datetime.now().astimezone().isoformat(), "stages": []}
    print(run_folder, flush=True)
    try:
        executable, container_data, cache, bundle_id = app_details(app)
        record["bundle_id"] = bundle_id
        record["input_archive_identity_sha256"] = app_identity(app)
        record["executable_sha256"] = sha256_file(executable)
        env = dict(os.environ)
        if args.mode == "media":
            result = run_media(executable, run_folder, env, cache, container_data)
        else:
            result = run_ewa(executable, run_folder, env, cache)
        record.update(result)
        if result["status"] != "passed":
            raise RuntimeError(result.get("error", "QA did not pass"))
    except KeyboardInterrupt:
        record.update(status="interrupted", error="Run interrupted")
        return_code = 130
    except Exception as exc:
        record.update(status="failed", error=f"{type(exc).__name__}: {exc}")
        return_code = 1
    else:
        return_code = 0
    finally:
        stages = []
        for stage_file in sorted(run_folder.rglob("*.stage.json")):
            try:
                stage = json.loads(stage_file.read_text())
                stage["name"] = str(stage_file.relative_to(run_folder)).removesuffix(".stage.json")
                stages.append(stage)
            except (OSError, ValueError) as exc:
                stages.append({"name": stage_file.name, "status": "unreadable", "error": str(exc)})
        record["stages"] = stages
        record["finished_at"] = datetime.datetime.now().astimezone().isoformat()
        manifest.write_text(json.dumps(record, indent=2) + "\n")
    return return_code


if __name__ == "__main__":
    sys.exit(main())
