# GrandTheftAgent · Brzegowo 2123

The Mac prototype *Waterline* starts in English. Walk up to Korda at the garage and press **E** to talk. Use **WASD** to move, **F** to enter or leave the van and **Space** to brake. Hold **Tab** outside a conversation for the street map. **L** switches between English and Polish during play and remembers your choice. **V** mutes the macOS dialogue voice.

In the planned campaign *The Last Rehearsal*, Ewa Mazur runs flood drills in a dry replica of Brzegowo. Her brother gets paid to play a tenant there. His daughter calls the place home. [English campaign pitch](docs/brzegowo-2123/kampania.md#english-pitch)

**„Próba generalna końca świata”** wygrała głosowanie nad nową fabułą. Ewa przygotowuje miasto na powódź. Gdy przychodzi wysoka woda, przed drzwiami brata staje rodzina z umową na jego mieszkanie. [Scenariusz w ośmiu rozdziałach](docs/brzegowo-2123/kampania.md) · [Wyniki głosowania i 50 kandydatur](docs/brzegowo-2123/wybor-fabuly/README.md)

Archiwum kampanii „Na pusto” obejmuje [scenariusz Igi](docs/glebia-2123/scenariusz.md), [plan misji](docs/glebia-2123/rozszerzenie/README.md) i [angielską adaptację](docs/glebia-2123/en/README.md). [Analiza GTA, Cyberpunka, RDR2 i Mad Maxa](docs/glebia-2123/analiza-gier.md)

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
| L | Przełącz między polskim i angielskim |
| V | Wycisz lub włącz głos systemowy wybranego języka |
| R, Esc | Zacznij historię od warsztatu, wyjdź z gry |

## Build on Apple Silicon

Install Unreal Engine 5.9.0 (Epic Games Launcher build 60738873), Xcode 27.2 (27B52) and the Metal Toolchain (27B47). Set UE_DIR if Unreal is outside /Users/Shared/Epic Games/UE_5.9. The build script selects /Applications/Xcode.app/Contents/Developer by default. It requires Python 3 and Git. The editor uses Epic's bundled PythonScriptPlugin.

    python3 Tools/build.py --drive-test --profile --ewa-test

Na Macu pierwsza sesja otwiera okno 1280 × 800. Jeśli starsza wersja zapamiętała pełny ekran i aplikacja zatrzymuje się przed pojawieniem się portu, możesz wymusić okno dla jednego uruchomienia. Zastąp ścieżkę własnym położeniem pakietu.

    open "/ścieżka/do/GrandTheftAgent.app" --args -windowed -ResX=1280 -ResY=800

Each run creates a directory under Artifacts. Its result.json names the revision and the packaged app. Open the app in Finder to play. The drive test plays both endings, files the housing appeal and drives both bridges in each language. It switches languages during the opening conversation and takes eight screenshots per language. The English log and images are in the run directory and the Polish set is in its `pl` subdirectory. The separate real-time profile checks both district packages for independent edits and measures two traversals of the same route. `--ewa-test` starts on the port map, presses Q to enter Ewa's episode, and plays both choices in English and Polish. It then opens the rehearsal map directly and checks that each run resumes from the same isolated save slot. The four slot IDs are recorded in `result.json`. Logs are under `ewa/<language>/<choice>` in the run directory. The human playtests use separate [session briefs for the port episode](docs/prototype-session.md) and [Ewa's rehearsal](docs/brzegowo-2123/proba-ewy-macos.md).

For just the packaged startup check, omit --drive-test and --profile. Use --cold for a separate, initially empty Unreal derived data cache. To edit the generated level, prepare the project before opening GrandTheftAgent.uproject.

    python3 Tools/build.py --prepare

Tools/port_map.py regenerates Content/Port before each build. Edit the recipe to keep a map change. Mission progression lives in Source/GrandTheftAgent/PortGame.cpp.

## Editing game text

Edit the UTF-8 tables in [Content/PortText](Content/PortText). Each row has a stable key, English copy in `SourceString` and Polish copy in `pl`. Put spoken lines and interaction prompts in `Dialog.csv`, HUD labels in `UI.csv` and world signs in `Signs.csv`. Keep format placeholders and mission IDs in both versions. Reference the key from the scene or the level recipe so the player can change language while the line or sign is on screen. Restart the editor after updating translations. For a one-off launch, pass `-language=en` or `-language=pl` after `open -n "/path/to/GrandTheftAgent.app" --args`.

World signs use an offline font atlas. If you change the glyph list or font settings in `Tools/port_map.py`, close the editor, remove the generated `Content/Port/F_PortSigns.uasset` and run `python3 Tools/build.py --prepare` to bake the new atlas.

The character portrait sheet in Art/T_DockPortraits.jpg was generated for this project with OpenAI ImageGen. The map recipe imports it at build time. Tools/port_sound.py generates the engine loop and footsteps.
