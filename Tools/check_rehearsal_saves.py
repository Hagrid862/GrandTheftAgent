#!/usr/bin/env python3
"""Run RehearsalSave disk compatibility tests in Unreal Editor with a disposable QA profile."""

import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile
import uuid

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "GrandTheftAgent.uproject"
TEST = "GrandTheftAgent.RehearsalSave.DiskCompatibility"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--engine",
        type=Path,
        default=Path(os.environ.get("UE_DIR", "/Users/Shared/Epic Games/UE_5.9")),
        help="Unreal Engine install directory. Defaults to UE_DIR or the local UE 5.9 install.",
    )
    args = parser.parse_args()
    editor = args.engine / "Engine/Binaries/Mac/UnrealEditor-Cmd"
    if not editor.is_file():
        parser.error(f"Unreal Editor command binary not found: {editor}")

    profile = uuid.uuid4().hex
    save = ROOT / "Saved/SaveGames/QA" / f"Ewa-{str(uuid.UUID(hex=profile)).upper()}.sav"
    if save.exists():
        parser.error(f"Refusing to overwrite an existing QA profile: {save}")

    with tempfile.TemporaryDirectory(prefix="EwaSaveQA-") as temp_dir:
        log_path = Path(temp_dir) / "unreal.log"
        build_log = Path(temp_dir) / "build.log"
        env = dict(os.environ)
        env.setdefault("DEVELOPER_DIR", "/Applications/Xcode.app/Contents/Developer")
        build = args.engine / "Engine/Build/BatchFiles/Mac/Build.sh"
        build_command = [
            str(build),
            "GrandTheftAgentEditor",
            "Mac",
            "Development",
            f"-Project={PROJECT}",
            "-NoUBA",
            "-WaitMutex",
        ]
        with build_log.open("w", encoding="utf-8") as log:
            build_result = subprocess.run(build_command, cwd=ROOT, env=env, stdout=log,
                                          stderr=subprocess.STDOUT, text=True, timeout=1200)
        if build_result.returncode:
            print(build_log.read_text(encoding="utf-8", errors="replace"))
            raise SystemExit(f"FAIL: Unreal editor target build returned {build_result.returncode}")

        command = [
            str(editor),
            str(PROJECT),
            "-NullRHI",
            "-nowrite",  # Keep the editor from creating config files in the source checkout.
            "-unattended",
            "-nop4",
            "-nosplash",
            "-stdout",
            "-FullStdOutLogOutput",
            f"-UserDir={temp_dir}",
            "-EwaTest",
            f"-EwaTestProfile={profile}",
            f"-ExecCmds=Automation RunTests {TEST};Quit",
        ]
        try:
            with log_path.open("w", encoding="utf-8") as log:
                result = subprocess.run(command, cwd=ROOT, env=env, stdout=log, stderr=subprocess.STDOUT,
                                        text=True, timeout=600)
        finally:
            save.unlink(missing_ok=True)

        output = log_path.read_text(encoding="utf-8", errors="replace")
    success = re.search(
        r"Test Completed\. Result=\{Success\} Name=\{DiskCompatibility\} Path=\{"
        + re.escape(TEST)
        + r"\}",
        output,
    )
    if result.returncode or not success:
        print(output)
        raise SystemExit(f"FAIL: Unreal automation returned {result.returncode} or did not report {TEST} success")
    if re.search(r"Result=\{Fail\}.*" + re.escape(TEST), output):
        print(output)
        raise SystemExit(f"FAIL: {TEST} reported a failed result")
    print(f"PASS: {TEST} used and removed isolated profile {profile}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
