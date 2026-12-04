#!/usr/bin/env python3
"""Prepare or verify the bundle version of a GrandTheftAgent Mac package."""

import argparse
import fcntl
import json
import os
from pathlib import Path
import plistlib
import re
import subprocess
import tempfile
from xml.parsers.expat import ExpatError

import build


def version(value, count):
    # UE feeds the last component to bash arithmetic, where leading zeros mean octal.
    number = r"(?:0|[1-9][0-9]*)"
    if not isinstance(value, str) or not re.fullmatch(rf"{number}(?:\.{number}){{{count - 1}}}", value):
        raise ValueError(f"Expected {count} decimal version components, got {value!r}")
    return tuple(map(int, value.split(".")))


def format_version(parts):
    return ".".join(map(str, parts))


def bundle(app):
    if app.suffix != ".app" or not app.is_dir():
        raise ValueError(f"Expected a packaged Mac .app directory: {app}")
    contents = app / "Contents"
    with (contents / "Info.plist").open("rb") as file:
        info = plistlib.load(file)
    if (not isinstance(info, dict) or info.get("CFBundlePackageType") != "APPL"
            or info.get("CFBundleSupportedPlatforms") != ["MacOSX"]):
        raise ValueError(f"Expected a macOS application plist in {app}")
    identifier = info.get("CFBundleIdentifier")
    if not isinstance(identifier, str) or not re.fullmatch(r"[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)+", identifier):
        raise ValueError(f"Invalid CFBundleIdentifier in {app}")
    name = info.get("CFBundleExecutable")
    if name not in ("GrandTheftAgent", "GrandTheftAgent-Mac-Shipping"):
        raise ValueError(f"Unexpected game executable {name!r} in {app}")
    executable = contents / "MacOS" / name
    pak = contents / "UE/GrandTheftAgent/Content/Paks/GrandTheftAgent-Mac.pak"
    if not executable.is_file() or not os.access(executable, os.X_OK) or not pak.is_file() or not pak.stat().st_size:
        raise ValueError(f"Missing game executable or cooked content in {app}")
    kind = subprocess.check_output(["/usr/bin/file", "-b", executable], text=True)
    if "Mach-O" not in kind or "executable" not in kind:
        raise ValueError(f"Expected a Mach-O executable in {app}")
    return identifier, name, version(info.get("CFBundleVersion"), 3)


def config_version(path):
    lines = [line for line in path.read_text().splitlines() if re.match(r"^\s*UE_MAC_BUILD_VERSION\b", line)]
    if len(lines) != 1 or not (match := re.fullmatch(r"\s*UE_MAC_BUILD_VERSION\s*=\s*(\S+)\s*", lines[0])):
        raise ValueError(f"Expected one UE_MAC_BUILD_VERSION assignment in {path}")
    return version(match[1], 3)


def local_file(root, relative, engine, *, generated=False):
    path = root / relative
    resolved = path.resolve()
    # User-selected build volumes can host generated Saved and Intermediate directories.
    if (path.is_symlink() or (not generated and resolved != path) or
            engine in resolved.parents or any(p.suffix == ".app" for p in resolved.parents) or
            (path.exists() and not path.is_file())):
        raise ValueError(f"Expected a regular checkout-local file at {path}")
    if any(p.exists() and not p.is_dir() for p in path.parents):
        raise ValueError(f"Invalid parent directory for {path}")
    return path


def prepare(project, engine, previous):
    identifier, _, old = bundle(previous)
    root = project.resolve(strict=True)
    engine = (engine / "Engine").resolve(strict=True)
    if (not (root / "GrandTheftAgent.uproject").is_file() or root == engine or engine in root.parents
            or any(p.suffix == ".app" for p in (root, *root.parents))):
        raise ValueError(f"Expected the GrandTheftAgent project directory: {root}")
    script = engine / "Build/BatchFiles/Mac/UpdateVersionAfterBuild.sh"
    if not script.is_file():
        raise ValueError(f"Missing UE version script: {script}")
    metadata = json.loads((engine / "Build/Build.version").read_text())
    cl = metadata.get("Changelist") if isinstance(metadata, dict) else None
    if type(cl) is not int or cl <= 0 or cl < old[0]:
        raise ValueError(f"Engine changelist {cl!r} cannot update {format_version(old)}")

    lock = local_file(root, "Saved/port-build.lock", engine, generated=True)
    lock.parent.mkdir(exist_ok=True)
    with lock.open("a") as held:
        try:
            fcntl.flock(held, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise ValueError(f"Another build is using {root}") from None
        counter = local_file(root, f"Build/Mac/{root.name}.PackageVersionCounter", engine)
        config = local_file(root, "Intermediate/Build/Versions.xcconfig", engine, generated=True)
        local = version(counter.read_text().removesuffix("\n"), 2) if counter.exists() else (0, 1)
        seed = max(local, old[1:]) if cl == old[0] else local
        if config.exists():
            current = config_version(config)
            if current[0] > cl:
                raise ValueError(f"{config} uses a newer engine changelist {current[0]}")
            if current[0] == cl:
                seed = max(seed, current[1:])
        if seed[1] >= 2**63 - 1:
            raise ValueError("The package counter exceeds UE's increment range")
        counter.parent.mkdir(parents=True, exist_ok=True)
        if not counter.exists() or local != seed:
            with tempfile.NamedTemporaryFile(mode="w", dir=counter.parent, delete=False) as tmp:
                tmp.write(format_version(seed))
            os.replace(tmp.name, counter)
        # UE's optional fourth argument mirrors the config to a second product directory.
        subprocess.run(["/bin/bash", script, root, "Mac", str(cl)], check=True)
        expected = (cl, seed[0], seed[1] + 1)
        if config_version(config) != expected or version(counter.read_text().removesuffix("\n"), 2) != expected[1:]:
            raise ValueError(f"UE did not generate the expected package version {format_version(expected)}")
    print(f"Prepared {identifier} at {format_version(expected)} in {config}")


def verify(previous, candidate):
    old_id, old_exe, old = bundle(previous)
    new_id, new_exe, new = bundle(candidate)
    if old_id != new_id or old_exe != new_exe:
        raise ValueError(f"Bundle ID and game configuration must match: {old_id}/{old_exe}, {new_id}/{new_exe}")
    if new <= old:
        raise ValueError(f"Candidate {format_version(new)} must be newer than {format_version(old)}")
    print(f"Verified {new_id}: {format_version(old)} -> {format_version(new)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    prep = commands.add_parser("prepare", help="generate the checkout's version before packaging")
    prep.add_argument("previous", type=Path, help="previous packaged .app")
    prep.add_argument("--project", type=Path, default=build.ROOT, help="directory containing GrandTheftAgent.uproject")
    prep.add_argument("--engine", type=Path, default=build.ENGINE.parent, help="UE installation containing Engine/")
    check = commands.add_parser("verify", help="compare two archived .app bundles")
    check.add_argument("previous", type=Path)
    check.add_argument("candidate", type=Path)
    args = parser.parse_args()
    try:
        if args.command == "prepare":
            prepare(args.project, args.engine, args.previous)
        else:
            verify(args.previous, args.candidate)
    except (ValueError, OSError, ExpatError, plistlib.InvalidFileException, subprocess.CalledProcessError) as error:
        parser.exit(1, f"{parser.prog}: {error}\n")


if __name__ == "__main__":
    main()
