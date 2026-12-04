# GrandTheftAgent · Brzegowo 2123

The Mac prototype *Waterline* starts in English. Walk up to Korda at the garage and press **E** to talk. Use **WASD** to move, **F** to enter or leave the van and **Space** to brake. Hold **Tab** outside a conversation for the street map. **L** switches between English and Polish during play and remembers your choice. **V** mutes the macOS dialogue voice.

Press **Q** during the opening conversation to play Ewa’s first episode in *The Last Rehearsal*. Ewa Mazur runs flood drills in a dry replica of Brzegowo. Her brother gets paid to play a tenant there. His daughter calls the place home. [English campaign pitch](docs/brzegowo-2123/kampania.md#english-pitch)

**„Próba generalna końca świata”** wygrała głosowanie nad nową fabułą. Ewa przygotowuje miasto na powódź. Gdy przychodzi wysoka woda, przed drzwiami brata staje rodzina z umową na jego mieszkanie. [Scenariusz w ośmiu rozdziałach](docs/brzegowo-2123/kampania.md) · [Wyniki głosowania i 50 kandydatur](docs/brzegowo-2123/wybor-fabuly/README.md)

Archiwum kampanii „Na pusto” obejmuje [scenariusz Igi](docs/glebia-2123/scenariusz.md), [plan misji](docs/glebia-2123/rozszerzenie/README.md) i [angielską adaptację](docs/glebia-2123/en/README.md). [Analiza GTA, Cyberpunka, RDR2 i Mad Maxa](docs/glebia-2123/analiza-gier.md)

## W aktualnej grze na Maca

Pakiet „Stan wody” zawiera „Martwą zmianę” i „Dwie tabliczki”. Po rozmowie z Kordą możesz przejechać przez port i oba mosty na Groblę. [Scenariusz tego pakietu](docs/glebia-2123/stan-wody-scenariusz.md) · [Atlas poprzedniej kampanii](docs/glebia-2123/atlas.html) · [Plan grywalnych ulic](docs/glebia-2123/plan-ulic.svg) · [Próba wersji na Maca](docs/glebia-2123/proba-macos.md)

[Macierz testów alfy](docs/qa/alpha-matrix.md) opisuje przejścia Igi i Ewy na Macu oraz próby przewidziane dla pełnej kampanii Ewy.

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
| Q | Przejdź do ćwiczenia Ewy. Jeśli historia Igi jest w toku, potwierdź drugim Q lub wróć klawiszem Backspace. |
| R, Esc | Zacznij historię od warsztatu, wyjdź z gry |

## Build on Apple Silicon

Install Unreal Engine 5.9.0 (Epic Games Launcher build 60738873), Xcode 27.2 (27B52) and the Metal Toolchain (27B47). Set UE_DIR if Unreal is outside /Users/Shared/Epic Games/UE_5.9. The build script selects /Applications/Xcode.app/Contents/Developer by default. It requires Python 3 and Git. The editor uses Epic's bundled PythonScriptPlugin.

    python3 Tools/build.py --drive-test --ewa-test --profile --district-profile

Na Macu pierwsza sesja otwiera okno 1280 × 800. Jeśli starsza wersja zapamiętała pełny ekran i aplikacja zatrzymuje się przed pojawieniem się portu, możesz wymusić okno dla jednego uruchomienia. Zastąp ścieżkę własnym położeniem pakietu.

    open "/ścieżka/do/GrandTheftAgent.app" --args -windowed -ResX=1280 -ResY=800

Each run writes a fresh directory in `Artifacts`. Open the `.app` named in `result.json` to play. The manifest records the revision, local changes, command arguments and skipped checks. Each external stage has a log and a `.stage.json` file with its duration and outcome.

| Change | Checks to run |
| --- | --- |
| Dialogue, signs or mission data | Run `python3 Tools/port_data.py` and the `source` CI job. The validator reports missing text keys before the editor starts. |
| Player interaction, dialogue code, save format or a shared game interface | Use `--drive-test --ewa-test` on the Mac. For changes to the save format, also run `python3 Tools/check_rehearsal_saves.py`. |
| Level layout, streaming, vehicles or a combined batch | Run the full command above from a clean checkout. Use the same Mac, resolution and graphics settings for performance comparisons. |

The Waterline test plays the two endings in both languages and takes eight screenshots per language. Its negative test enters the radio branch, unloads the appeal office and requests the missing office package on the return journey. The Ewa test uses one isolated slot for each language and choice. It starts with Q in the port, resumes an active checkpoint in a new process and reopens the finished episode in a third process. Separate slots exercise the same saves after the route sign moves, changes or disappears. The test also reads the original v1 bytes and checks that a failed read preserves the file.

`--profile` verifies independent district edits and measures the two bridges. `--district-profile` opens two fresh sessions. In each, Iga takes the radio branch, reaches the address objective and crosses the district boundary by van and on foot. Each session includes a warm-up and three measured round trips. Player observations have their own forms for [Waterline](docs/prototype-session.md) and [Ewa](docs/brzegowo-2123/proba-ewy-macos.md).

Run the packaged district checks without rebuilding. Choose either mode:

    python3 Tools/check_district_continuity.py "/path/to/GrandTheftAgent.app" --artifacts Artifacts --mode media
    python3 Tools/check_district_continuity.py "/path/to/GrandTheftAgent.app" --artifacts Artifacts --mode ewa

Each command creates a new run directory with a manifest and stage logs. Media mode collects only that run's UUID-named master WAV files and game viewport frames. Ewa mode checks the outbound quiet and inbound microphone bridge checkpoints, continues each isolated profile and resumes its completed save. Use a packaged Development app on macOS. Listen to the WAV files and inspect the screenshots separately.

Every packaged Mac Development QA launch adds `-LLM`, including startup, language checks, Waterline, Ewa, the missing-map check and both performance profiles. Diagnostic runs on the installed Unreal 5.9 build reported the tracker enabled with CSV and trace writers off. The performance measurements use this LLM tracking configuration, so compare them with runs made under the same settings. `result.json` records the requested flag, while packaged stage logs show the engine's observed runtime state.

For a package and startup check, run `python3 Tools/build.py` with no options. Use --cold for a separate, initially empty Unreal derived data cache. To edit the generated level, prepare the project before opening GrandTheftAgent.uproject.

    python3 Tools/build.py --prepare

Tools/port_map.py regenerates Content/Port before each build. Edit the recipe to keep a map change. Mission progression lives in Source/GrandTheftAgent/PortGame.cpp.

## Editing game text

Edit the UTF-8 tables in [Content/PortText](Content/PortText). Each row has a stable key, English copy in `SourceString` and Polish copy in `pl`. Put spoken lines and interaction prompts in `Dialog.csv`, HUD labels in `UI.csv` and world signs in `Signs.csv`. Keep format placeholders and mission IDs in both versions. Reference the key from the scene or the level recipe so the player can change language while the line or sign is on screen. Restart the editor after updating translations. For a one-off launch, pass `-language=en` or `-language=pl` after `open -n "/path/to/GrandTheftAgent.app" --args`.

World signs use an offline font atlas. If you change the glyph list or font settings in `Tools/port_map.py`, close the editor, remove the generated `Content/Port/F_PortSigns.uasset` and run `python3 Tools/build.py --prepare` to bake the new atlas.

The character portrait sheet in Art/T_DockPortraits.jpg was generated for this project with OpenAI ImageGen. The map recipe imports it at build time. Tools/port_sound.py generates the engine loop and footsteps.
