# GrandTheftAgent · Brzegowo 2123

**„Na pusto”** to nowy scenariusz kampanii. Kierowczyni Iga Majewska kradnie holownik podczas aukcji transmitowanej na żywo. Jej brat odzywa się z pływającej stoczni. Zostanie z pasażerami, dopóki sami nie zdecydują, gdzie wysiąść. Pełny projekt obejmuje osiem rozdziałów z 96 misjami głównymi i 48 pobocznymi.

[Scenariusz całej gry](docs/glebia-2123/scenariusz.md) · [Kto jest kim w Brzegowie](docs/glebia-2123/nazwy.md) · [Historie poboczne](docs/glebia-2123/kampania/historie-poboczne.md) · [Analiza GTA, Cyberpunka, RDR2 i Mad Maxa](docs/glebia-2123/analiza-gier.md) · [Plan grywalnych prób](docs/glebia-2123/plan.md)

## W aktualnej grze na Maca

Pakiet „Stan wody” zawiera „Martwą zmianę” i „Dwie tabliczki”. Po rozmowie z Kordą możesz przejechać przez port i oba mosty na Groblę. [Scenariusz tego pakietu](docs/glebia-2123/stan-wody-scenariusz.md) · [Atlas poprzedniej kampanii](docs/glebia-2123/atlas.html) · [Plan grywalnych ulic](docs/glebia-2123/plan-ulic.svg) · [Próba wersji na Maca](docs/glebia-2123/proba-macos.md)

Podejdź do rozmówcy i naciśnij **E**. W rozmowie tym samym klawiszem przechodzisz do kolejnej kwestii. Po rozmowie z Kordą możesz wsiąść do furgonu i jechać do hali 03. Na minimapie szukaj litery A. Przy przekazaniu księgi możesz się wycofać, dopóki samodzielnie nie potwierdzisz decyzji.

| Klawisz | Działanie |
| --- | --- |
| WASD lub strzałki | Chodzenie, a w furgonie jazda i cofanie |
| Mysz, lewy Shift | Obrót kamery pieszej, bieg |
| F | Wsiądź lub wysiądź po zatrzymaniu |
| Spacja | Hamulec |
| E, Backspace | Rozmawiaj lub potwierdź, odejdź z księgą |
| Tab (przytrzymaj poza rozmową) | Pełny plan ulic i pozycja Igi |
| V | Wycisz lub włącz polski głos systemowy |
| R, Esc | Zacznij historię od warsztatu, wyjdź z gry |

## Build on Apple Silicon

Install Unreal Engine 5.9.0 (Epic Games Launcher build 60738873), Xcode 27.2 (27B52) and the Metal Toolchain (27B47). Set UE_DIR if Unreal is outside /Users/Shared/Epic Games/UE_5.9. The build script selects /Applications/Xcode.app/Contents/Developer by default. It requires Python 3 and Git. The editor uses Epic's bundled PythonScriptPlugin.

    python3 Tools/build.py --drive-test --profile

Na Macu pierwsza sesja otwiera okno 1280 × 800. Jeśli starsza wersja zapamiętała pełny ekran i aplikacja zatrzymuje się przed pojawieniem się portu, możesz wymusić okno dla jednego uruchomienia. Zastąp ścieżkę własnym położeniem pakietu.

    open "/ścieżka/do/GrandTheftAgent.app" --args -windowed -ResX=1280 -ResY=800

Each run creates a directory under Artifacts. Its result.json names the revision and the packaged app. Open the app in Finder to play. The drive log follows both endings in the standalone app. It also resolves the housing appeal after each ending, drives both bridges and saves eight screenshots. The separate real-time profile checks both district packages for independent edits and measures two traversals of the same route. The human playtest uses a separate [session brief](docs/prototype-session.md).

For just the packaged startup check, omit --drive-test and --profile. Use --cold for a separate, initially empty Unreal derived data cache. To edit the generated level, prepare the project before opening GrandTheftAgent.uproject.

    python3 Tools/build.py --prepare

Tools/port_map.py regenerates Content/Port before each build. Edit the recipe to keep a map change. Dialogue and mission progression live in Source/GrandTheftAgent/PortGame.cpp.

The character portrait sheet in Art/T_DockPortraits.jpg was generated for this project with OpenAI ImageGen. The map recipe imports it at build time. Tools/port_sound.py generates the engine loop and footsteps.
