"""Exercise the local worker role against a disposable publishing target on macOS."""
import json
from pathlib import Path
import socket
import subprocess
import tempfile

with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp).resolve()
    work = root / "work"
    work.mkdir()
    publish = root / "publish.git"
    subprocess.run(["git", "init", "-q", "--bare", publish], check=True)
    subprocess.run(["git", "init", "-q", work], check=True)
    profile = ('(version 1)(allow default)(deny network*)(deny file-write*)'
               f'(allow file-write* (subpath {json.dumps(str(work))}) (literal "/dev/null"))')
    def worker(command):
        return subprocess.run(["/usr/bin/sandbox-exec", "-p", profile, *command],
                              cwd=work, capture_output=True, text=True)
    commit = worker(["git", "-c", "user.name=Worker", "-c", "user.email=worker@localhost",
                     "-c", "commit.gpgsign=false", "commit", "--allow-empty", "-m", "worker test"])
    assert commit.returncode == 0, commit.stderr
    push = worker(["git", "push", str(publish), "HEAD:refs/heads/main"])
    assert push.returncode != 0, push.stdout
    assert not subprocess.check_output(["git","-C",publish,"for-each-ref"])
    with socket.socket() as listener:
        listener.bind(("127.0.0.1",0))
        listener.listen()
        probe = worker(["/usr/bin/python3", "-c",
                        f"import socket; socket.create_connection(('127.0.0.1',{listener.getsockname()[1]}),2)"])
        assert probe.returncode and "Operation not permitted" in probe.stderr, probe.stderr
    print("Worker commit passed. Sandbox blocked bare-remote main update and TCP connection.")
