"""Exercise the local build lock, process group and manifest on a disposable checkout."""
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time
import unittest

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))
import build
from port_package_log import MissingContent, check_content


class BuildLifecycle(unittest.TestCase):
    def test_unreal_streamed_package_error_accepts_the_expected_map(self):
        dependency = "/Game/Port/L_GroblaObjectives_Missing"
        message = f"LogLevelStreaming: Error: Couldn't find file for package {dependency}."
        check_content(Path("test.log"), message, dependency)
        with self.assertRaises(MissingContent):
            check_content(Path("test.log"), message)

    def test_expected_missing_package_cannot_hide_a_second_missing_asset(self):
        dependency = "/Game/Port/L_GroblaObjectives_Missing"
        other = "/Game/Port/L_Rehearsal"
        log = Path("test.log")
        for content in ((dependency, other), (other, dependency)):
            output = "\n".join(f"LogStreaming: Error: Failed to load {asset}" for asset in content)
            with self.assertRaises(MissingContent) as caught:
                check_content(log, output, dependency)
            self.assertEqual(caught.exception.asset, other)

    def test_interruption_then_failed_retry(self):
        with tempfile.TemporaryDirectory() as tmp:
            workspace = Path(tmp)
            project = workspace / "project"
            subprocess.run(["git", "clone", "--quiet", "--local", str(TOOLS.parent), project], check=True)
            revision = subprocess.check_output(["git", "-C", TOOLS.parent, "rev-parse", "HEAD"], text=True).strip()
            subprocess.run(["git", "-C", project, "checkout", "--quiet", "--detach", revision], check=True)
            engine = workspace / "UE/Engine"
            batch = engine / "Build/BatchFiles/Mac/Build.sh"
            batch.parent.mkdir(parents=True)
            (engine / "Build/Build.version").write_text("{}")
            batch.write_text("#!/bin/sh\necho READY\nexec sleep 120\n")
            batch.chmod(0o755)
            command = [sys.executable, project / "Tools/build.py", "--prepare"]
            env = dict(os.environ, UE_DIR=str(engine.parent))
            with subprocess.Popen(command, env=env, stdout=subprocess.PIPE, text=True) as process:
                try:
                    first = Path(process.stdout.readline().strip())
                    log = first / "editor.log"
                    deadline = time.monotonic() + 10
                    while not (log.exists() and "READY" in log.read_text()):
                        if process.poll() is not None or time.monotonic() >= deadline:
                            self.fail("mock editor did not start")
                        time.sleep(.025)
                    busy = subprocess.run(command, env=env, capture_output=True, text=True, timeout=5)
                    self.assertNotEqual(busy.returncode, 0)
                    self.assertIn("Another build", busy.stderr)
                    process.send_signal(signal.SIGTERM)
                    process.communicate(timeout=10)
                    self.assertEqual(process.returncode, 130)
                finally:
                    if process.poll() is None:
                        process.terminate()
                        process.wait(timeout=10)
            batch.write_text("#!/bin/sh\nexit 8\n")
            retry = subprocess.run(command, env=env, capture_output=True, text=True, timeout=10)
            self.assertNotEqual(retry.returncode, 0)
            last = Path(retry.stdout.splitlines()[0])
            self.assertNotEqual(first, last)
            self.assertEqual(json.loads((first / "result.json").read_text())["status"], "interrupted")
            self.assertEqual(json.loads((last / "result.json").read_text())["status"], "failed")

    def test_timeout_stops_stage_and_rejects_old_marker(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            log = folder / "test.log"
            log.write_text("OLD PASS")
            with self.assertRaises(subprocess.TimeoutExpired):
                build.stage("test", [sys.executable, "-c", "import time; time.sleep(120)"],
                            folder, os.environ, .3, "OLD PASS")
            self.assertNotIn("OLD PASS", log.read_text())
            with self.assertRaises(RuntimeError):
                build.stage("test", [sys.executable, "-c", "print('incomplete')"],
                            folder, os.environ, 5, "OLD PASS")


if __name__ == "__main__":
    unittest.main()
