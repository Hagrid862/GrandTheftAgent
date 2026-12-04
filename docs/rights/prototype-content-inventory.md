# Rejestr materiałów prototypu

Stan sprawdzenia na 4 grudnia 2026 r. Dokument obejmuje bieżący prototyp Igi *Waterline* i grywalny odcinek Ewy w Brzegowie. Nie obejmuje archiwalnej kampanii „Na pusto”. Rejestr opisuje pliki i zależności znalezione w repozytorium oraz lokalnym Unreal Engine 5.9. Nie potwierdza jeszcze prawa do publicznego wydania całego pakietu.

## Materiały w bieżącym buildzie

| Materiał | Pochodzenie znalezione w projekcie | Status i czynność przed wydaniem |
| --- | --- | --- |
| Modele, materiały i mapy | `Tools/port_map.py` i `Tools/rehearsal_map.py` tworzą geometrię, kolory, znaki i rozkład ulic. Geometria korzysta z `/Engine/BasicShapes/Cube`, `Cylinder`, `Sphere` i `BasicShapeMaterial`. Pliki `Content/Port/*.uasset` i mapy są generowane. `.gitignore` wyklucza ten katalog. | Kod i receptury są w repozytorium. Przed przekazaniem pakietu trzeba sprawdzić, czy generowane zasoby pozostają częścią builda Unreal i czy paczka zawiera je wyłącznie jako element gry. Aktualne warunki Epic opisują dystrybucję Licensed Content w produkcie w postaci object code oraz ograniczają oddzielne rozpowszechnianie źródłowych zasobów. Sprawdzić warunki dla konkretnej platformy i typu dystrybucji. |
| Font znaków | Generator `Tools/port_map.py` pobiera `Roboto-Bold.ttf` z `Engine/Content/Slate/Fonts`, a następnie zapisuje glifową atlasę `F_PortSigns`. Lokalna instalacja UE 5.9 nie zawierała pliku licencji Roboto obok tego fontu. Metadane źródłowego projektu Roboto wskazują SIL Open Font License. | Dodać kopię właściwego `OFL.txt` do materiałów licencyjnych wydania i zachować nazwę Roboto oraz dane autorów. Sprawdzić w produkcie dokładny sposób uwzględnienia fontu i jego atlasu. Źródła: [OFL Roboto](https://github.com/googlefonts/roboto-3-classic/blob/main/OFL.txt) i [metadane Roboto](https://github.com/google/fonts/blob/main/ofl/roboto/METADATA.pb). |
| Portretowa plansza postaci | `Art/T_DockPortraits.jpg`, 1024 × 1024, jest śledzona w Git od commitu `f14c6f3` z 3 grudnia 2026 r. Generator importuje ją do mapy jako `T_DockPortraits`. W repozytorium nie znalazłem informacji o narzędziu lub źródle utworzenia obrazu ani warunkach użycia. | Pochodzenie i uprawnienia pozostają niepotwierdzone. Uzupełnić zapis o twórcę, metodę utworzenia, źródło bazowe, użyte narzędzie i obowiązujące warunki. Do tego czasu nie oznaczać portretów jako rozliczonych prawnie. |
| Dźwięki kroków i silnika | `Tools/port_sound.py` generuje pliki WAV z kodu. Dźwięk silnika wynika z sumy przebiegów, a odgłos kroków z szumu o stałym ziarnie. Generator importuje je do mapy jako `S_Footstep` i `S_VanMotor`. Nie korzysta z nagrań źródłowych. | Własny generator i brak zależności od bibliotek próbek stwierdzono w repozytorium. Dodać odnośnik do tego rejestru przy kolejnej rewizji generatora. |
| Dialogi i głosy | Teksty gry pochodzą z `Content/PortText/*.csv`. `PortSpeechMac.mm` wywołuje systemowe `AVSpeechSynthesizer` z językiem `en-US` albo `pl-PL`. Projekt nie dostarcza nagrań głosowych. Dostępność i brzmienie zależą od głosów zainstalowanych w macOS. | Nie pakować głosów Apple jako plików gry. Testy na macOS potwierdziły głosy `Samantha` i `Zosia` w tym środowisku. To nie potwierdza ich dostępności u innych graczy ani warunków dla innych platform. Apple opisuje dobór głosu przez [AVSpeechSynthesisVoice](https://developer.apple.com/documentation/avfaudio/avspeechsynthesisvoice). |
| Wtyczki i kod silnika | `GrandTheftAgent.uproject` włącza `PythonScriptPlugin` wyłącznie dla edytora. Nie zawiera aktywnych Marketplace ani innych zewnętrznych wtyczek. Projekt używa UE 5.9 i jego API. | Sprawdzić ponownie zależności faktycznego pakietu oraz wybrany kanał. Punkt odniesienia: [Unreal Engine EULA](https://www.unrealengine.com/eula/unreal) i [Epic Content License Agreement](https://www.unrealengine.com/eula/content). |

## Dane zapisywane podczas gry i testów

Gra zapisuje postęp Ewy i wybór gracza lokalnie w `ProjectSavedDir/SaveGames/Ewa.sav`. Flaga `-PortDistrictProfile` uruchamia dodatkowy pomiar i zapisuje wyniki w logu. Flagi `-PortDistrictMedia` i obsługa nagrywania głosu oraz obrazu są wyłączone w kompilacji Shipping. W developerskich sprawdzeniach obrazy trafiają do katalogu zrzutów ekranu, a dźwięk wyjścia silnika do `ProjectSavedDir/BouncedWavFiles`. Narzędzie budowania używa tych trybów w lokalnych sprawdzeniach pakietu. W kodzie rozgrywki nie znalazłem wysyłania tych plików ani danych zapisu do usługi sieciowej. Przed wydaniem sprawdzić konfigurację Shipping i ponowić wyszukiwanie telemetrii w połączonej rewizji.

## Dystrybucja i pozostałe kroki

Obecny produkt jest prototypem na macOS. Projekt nie wskazuje zatwierdzonego sklepu ani innego publicznego kanału. Nie da się więc jeszcze sprawdzić jego wymogów wobec oznaczeń, zgłoszeń, ocen wiekowych, prywatności i plików pakietu. Nie tworzyć zgłoszeń akceptacyjnych dla kanału, którego jeszcze nie wybrano.

Przed dystrybucją należy:

1. Ustalić pochodzenie i warunki obrazu `T_DockPortraits.jpg` albo zastąpić go materiałem o udokumentowanych prawach.
2. Dołączyć tekst SIL Open Font License dla Roboto i sprawdzić atlas fontu w spakowanej grze.
3. Przejrzeć listę zależności gotowego pakietu pod kątem zasobów Unreal i wtyczek.
4. Wybrać kanał, sprawdzić jego aktualne warunki i wymagane oznaczenia oraz osobno zapisać decyzje o ocenach i zgodności.
5. Zbudować Shipping z docelowej rewizji i sprawdzić, że kod profilu, obrazy oraz pliki WAV QA nie zapisują się podczas normalnej gry.

Po wykonaniu tych kroków zaktualizować [M5.07 na GitHubie](https://github.com/Hagrid862/GrandTheftAgent/issues/57). Odbioru całego issue nie zaliczać na podstawie samego lokalnego audytu. Nadal brakuje potwierdzenia pochodzenia portretu oraz wymagań konkretnego kanału dystrybucji.
