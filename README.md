# GrandTheftAgent

Basen Siedem is a short courier game for macOS. Drive the last reel of a film to the island ferry before it sails.

## Build on Apple Silicon

Install Unreal Engine 5.9.0 (Epic Games Launcher build 60738873), Xcode 27.2 (27B52) and the Metal Toolchain (27B47). Set UE_DIR if Unreal is outside /Users/Shared/Epic Games/UE_5.9. The build script selects /Applications/Xcode.app/Contents/Developer by default. It requires Python 3 and Git. The editor uses Epic's bundled PythonScriptPlugin.

    python3 Tools/build.py

Each run creates a directory under Artifacts with separate editor, map, cook/package and startup logs. Its result.json names the revision and the packaged .app. Open that app in Finder to play. A failed stage returns a nonzero exit code. Use --cold for a separate, initially empty Unreal derived data cache.

To work in the editor, run the following first, then open GrandTheftAgent.uproject.

    python3 Tools/build.py --prepare

Tools/port_map.py is the source for the level and its palette. It regenerates Content/Port before the build. Change the recipe to keep a map edit. L_ names a level and MI_ names a material instance. Technical decisions live in docs.

## Playing Basen Siedem

WASD or the arrow keys steer, accelerate and reverse. Space brakes. Stop by dispatch and press E to take the reel. The ferry leaves in 26 seconds. Stop under the yellow gate marked 7 and press E to deliver. R starts another run and Esc exits. The best time margin lasts until you quit.

To run the packaged keyboard and collision checks, use:

    python3 Tools/build.py --drive-test

The drive log records both routes, the warehouse collision, a missed ferry and retries. The check saves screenshots beside the log. The human playtest protocol is in [the session brief](docs/prototype-session.md).
