# Building and handing off the port prototype

## Permissions and handoff

The development role edits project source, generates the port level, builds and tests locally, commits its changes and updates the project's issues. The owner decides purchases, changes to account permissions or billing, and distribution of an executable. A plugin that adds a paid service or changes that access needs the owner's decision. To request one, record the operation, cost, destination and why the current build needs it.

Keep a local commit and the directory containing result.json when pausing. On resumption, check the current branch, dirty files and the last passing stage. A handoff names the commit, app, command, observed result and remaining acceptance checks. Save logs for both failed and passing attempts. The original workspace deletion of BACKLOG.md predates this prototype.

On macOS, run python3 Tools/check_worker.py to repeat the worker-role trial. A temporary sandbox permits a commit in a working repository. The same process cannot update main in a separate bare repository or open a TCP connection to a listening socket. This test exercises the local restricted role. The signed-in GitHub account has administrator access. Use that account only for authorized tracker and source-review operations.

## Build and asset checks

Use the launcher and terminal command in the README. This project regenerates Content/Port from Python using the stock engine shapes. The prototype source and its CI checkout transfer zero LFS objects. For hand-authored Unreal binaries, reserve a package before editing and follow [the existing LFS procedure](unreal-source-control-plan.md). The hosted LFS round trip in #3 is open. The owner's billing endpoint returned HTTP 404 and requested the user scope.

The port uses the editor Python plugin bundled with Epic's engine build 60738873. The project needs no Marketplace content. Obtain Unreal through Epic Games Launcher and Xcode 27.2 (27B52) through Apple Developer Downloads. With that Xcode selected, xcodebuild -downloadComponent MetalToolchain restores the Metal compiler. The original installation identifiers are in [the toolchain record](unreal-macos-verification.md).

For the level edit test, generate the port in a disposable checkout, make a byte-for-byte copy of Content/Port/L_Quayside.umap, and hash the content files. Run Tools/map_trial.py through UnrealEditor-Cmd's Python commandlet with PORT_GATE_TRIAL=move. Run it in a second process with PORT_GATE_TRIAL=changed. The gate crossbar rises from 842.5 to 962.5 cm. Restore just the saved map and run it again with PORT_GATE_TRIAL=restored. Compare all hashes with the original inventory. This test needs neither an interactive editor session nor an Unreal MCP server.

## Blender reimport

The quay marker is an original fixture made for this repository. Tools/import_trial/make_marker.py generates its editable Blender file and two FBX revisions. To reproduce it in a clean checkout, build the editor target, install the Blender Python module bpy==5.3.0 in a Python 3.13 environment and run:

    python Tools/import_trial/make_marker.py /absolute/path/to/fixture

The arm64 macOS wheel SHA-256 is 75f306ce22e7f020021bee53810343bd21d8fbd8e48c060bcbf3b7dfb61caac5. The scene uses metres, Z up, a mesh-only FBX and unit conversion. Set PORT_IMPORT_TRIAL to the fixture directory. Run Tools/import_trial/check_import.py using UnrealEditor-Cmd -run=pythonscript on the disposable project. Set PORT_IMPORT_REOPEN=1 for a second invocation. The test reimports into the same mesh, saves /Game/ImportTrial/L_Marker and reopens it. This map belongs to the trial checkout. `Config/DefaultGame.ini` lists `/Game/Port/L_Quayside` and `/Game/Port/L_Rehearsal` in `MapsToCook` and always cooks `/Game/Port` through `DirectoriesToAlwaysCook`. The trial map is outside that cook directory.

For future imported assets, record the author or generator, source revision, original file, license or permission, export settings, and destination package alongside the asset. Retain the source used for reimport.

## Local and remote checks

The repository reported zero self-hosted runners and zero pre-existing Actions workflows. Our UE installation occupies 50 GiB. GitHub lists 14 GB of SSD for a standard hosted macOS runner. Run the Unreal cook, Metal rendering and packaged keyboard check on the Mac Studio. The public repository can run the Python, descriptor and generated-file checks on a standard Linux runner. These checks use no paid runner or uploaded build artifact. Keep the two most recent local run directories and any log referenced by an open issue until it is resolved. [GitHub runner specifications](https://docs.github.com/en/actions/how-tos/write-workflows/choose-where-workflows-run/choose-the-runner-for-a-job)

## Project board

The Status field retains the original item assignments and has the five requested stages. The Wynik odbioru field distinguishes Zaliczono from Zakres nieuruchomiony. Issue #11 went through ready, in progress and review. A draft item records the inactive hosted Unreal cook. Use the task or bug form in .github/ISSUE_TEMPLATE for new work. A task in review needs its build and the result of its checks.

## Resuming a map edit in a second session

On 3 December 2026 two Codex sessions added the route and departure time to Ewa’s bus timetable. The expected source changes were one bilingual row in `Content/PortText/Rehearsal.csv` and one edit to `Tools/rehearsal_map.py`. The generated content belonged to `L_Rehearsal` and reused the installed sign font.

The first session stopped after adding `Sign.TimetableRoute` to the table. `python3 Tools/port_data.py` failed because the map never used it. The next session reproduced the failure, placed the second line under the existing heading and checked that reopening the map found both keys. The tracked diff contained the two expected source files. Six pre-existing local packaging files retained their SHA-256 hashes. The first editing session took about one minute and the second took 3 min 26 s. Both used the same checkout in sequence.

During review, the measuring code had treated the bottom-aligned text as top-aligned. Once that was corrected, Unreal measured the Polish heading at 156.04 cm on a 155 cm board. Reducing the heading size from 17 to 15 let both language versions pass the editor check at revision `1ba3267`. This correction and the build time belong in the estimate for similar signs. Player testing and approval of a public build still require their assigned reviewers.
