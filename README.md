# GrandTheftAgent

„Martwa zmiana” to grywalny prolog kryminału na macOS. Grasz Igą Lis. Chcesz otworzyć warsztat po ojcu, ale klucze ma Korda. Pod zamkniętą bramą proponuje ci układ.

## Pierwsza scena

Podejdź do rozmówcy i naciśnij **E**. W rozmowie tym samym klawiszem przechodzisz do kolejnej kwestii. Po rozmowie z Kordą możesz wsiąść do furgonu i jechać do hali 03. Na minimapie szukaj litery A. Przy przekazaniu księgi możesz się wycofać, dopóki samodzielnie nie potwierdzisz decyzji.

| Klawisz | Działanie |
| --- | --- |
| WASD lub strzałki | Chodzenie, a w furgonie jazda i cofanie |
| Mysz, lewy Shift | Obrót kamery pieszej, bieg |
| F | Wsiądź lub wysiądź po zatrzymaniu |
| Spacja | Hamulec |
| E, Backspace | Rozmawiaj lub potwierdź, odejdź z księgą |
| V | Wycisz lub włącz polski głos systemowy |
| R, Esc | Zacznij rozdział od początku, wyjdź z gry |

## Build on Apple Silicon

Install Unreal Engine 5.9.0 (Epic Games Launcher build 60738873), Xcode 27.2 (27B52) and the Metal Toolchain (27B47). Set UE_DIR if Unreal is outside /Users/Shared/Epic Games/UE_5.9. The build script selects /Applications/Xcode.app/Contents/Developer by default. It requires Python 3 and Git. The editor uses Epic's bundled PythonScriptPlugin.

    python3 Tools/build.py --drive-test

Each run creates a directory under Artifacts. Its result.json names the revision and the packaged app. Open the app in Finder to play. The drive log follows both endings in the standalone app. The run saves five screenshots beside that log. The human playtest uses a separate [session brief](docs/prototype-session.md).

For just the packaged startup check, omit --drive-test. Use --cold for a separate, initially empty Unreal derived data cache. To edit the generated level, prepare the project before opening GrandTheftAgent.uproject.

    python3 Tools/build.py --prepare

Tools/port_map.py regenerates Content/Port before each build. Edit the recipe to keep a map change. Dialogue and mission progression live in Source/GrandTheftAgent/PortGame.cpp.

The character portrait sheet in Art/T_DockPortraits.jpg was generated for this project with OpenAI ImageGen. The map recipe imports it at build time. Tools/port_sound.py generates the engine loop and footsteps.
