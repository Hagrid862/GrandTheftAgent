# Port i Grobla na macOS

3 grudnia 2026 r. W samodzielnej grze Iga dwukrotnie doprowadziła sprawę Basi do przyjęcia odwołania. Raz miała klucze od Kordy, raz księga była już w Radiu Rysa. W obu przejściach na drzwiach widniało B-14, czytnik podawał B-41, a okienko wydało jedno potwierdzenie G-014. Po powrocie do portu stan garażu i radia odpowiadał wyborowi z prologu.

![Iga przy drzwiach B-14. Obok czytnik B-41 i polskie napisy rozmowy z Basią.](klatka-b14.jpg)

## Sprzęt i powtórzenie

Mac Studio, Apple M3 Ultra, 96 GB, macOS 27.3 (26C5056a). Unreal Engine 5.9.0, CL 60738873, Xcode 27.2 (27B52). Pakiet Mac Development z Metal SM6 zbudowano z czystej kopii rewizji `08dda923018fa93414530039802f716db4c04166`. Do odtworzenia w katalogu projektu służy polecenie:

    python3 Tools/build.py --drive-test --profile

Skrypt buduje edytor, generuje obie mapy, otwiera je ponownie, wykonuje próby edycji, pakuje grę i uruchamia testy w osobnych procesach. Opcja `--artifacts` pozwala wybrać katalog wyników. Ten przebieg zapisano lokalnie w `Builds/20261203-173523-u3mm1pte`. Plik `result.json` zawiera wynik `passed` i ścieżkę do aplikacji. W katalogu są też pełne logi i osiem klatek z rozgrywki.

Kopię aplikacji przeniesiono poza katalog pakowania i uruchomiono przez macOS Launch Services. Pojawiło się okno 1280 × 832 pkt z wczytaną mapą portu. Silnik zgłosił gotowość pierwszej sceny po 1,64 s i rozpoczęcie polskiej kwestii Igi. Czas liczony jest od inicjalizacji silnika. Test nowego procesu używał lokalnych pamięci podręcznych Metal.

## Dwie przeprawy przy 45 km/h

Furgon rusza spod warsztatu, przecina Most Solny i wraca do portu Mostem Wagi. Automat naciska klawisze jazdy oraz skrętu. W osobnym pomiarze czasu rzeczywistego samochód jedzie tę samą trasę dwukrotnie w jednym procesie. Rozdzielczość renderowania wynosi 1280 × 800. HUD i minimapa są widoczne. Pierwsze okrążenie zaczyna się po uruchomieniu gry, drugie korzysta z zasobów rozgrzanych przejazdem. Oba obszary pozostają w pamięci.

| Okrążenie | Klatki | Mediana | 95. centyl | 99. centyl | Maksimum | Szczyt pamięci procesu w próbkach |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Pierwsze | 2609 | 8,07 ms | 9,26 ms | 9,39 ms | 10,36 ms | 3516 MiB |
| Drugie | 2562 | 8,46 ms | 13,28 ms | 15,22 ms | 17,21 ms | 3553 MiB |

| Okrążenie | Czas na Solnym | Najdłuższa klatka na Solnym | Czas na Wagi | Najdłuższa klatka na Wagi | Największa prędkość |
| --- | ---: | ---: | ---: | ---: | ---: |
| Pierwsze | 2,24 s | 9,40 ms | 2,24 s | 10,16 ms | 45,0 km/h |
| Drugie | 2,24 s | 16,02 ms | 2,23 s | 17,21 ms | 45,0 km/h |

Czas przeprawy obejmuje 28 m między brzegami. Pomiar profilu rozpoczął się w nowym procesie, w którym pierwsza grywalna scena pojawiła się po 1,27 s. Oba okrążenia zmieściły się w budżetach z [planu M2](plan.md). Dla tych dwóch dzielnic utrzymujemy oddzielne pakiety map i wspólne wczytanie przy starcie. Przed wykończeniem Targu powtarzamy próbę z pasażerami oraz przy przekraczaniu granicy ładowanej dzielnicy. Przekroczenie budżetu oznacza najpierw ograniczenie liczby aktywnych pojazdów lub detali i ponowny przejazd.

![Plan ulic wywołany klawiszem Tab podczas jazdy przez Most Solny. Biały punkt pokazuje położenie gracza nad kanałem.](klatka-mapa.jpg)

## Zachowanie map i misji

- Edytor zmienił położenie jednego elementu w porcie, zapisał dzielnicę i ponownie otworzył mapę. Zmieniła się suma SHA-256 pakietu portu. Suma Grobli pozostała zgodna z oryginałem. Osobna próba w Grobli dała wynik odwrotny. Przed pakowaniem skrypt przywrócił i sprawdził oba oryginały.
- Test fabuły przeprowadził Igę pieszo przez każdy z mostów w osobnym wariancie. Przy drzwiach sprawdził także furgon zasłaniający kamerę. W takiej sytuacji widok wraca nad ramię Igi. W trzecim przebiegu gracz przejechał przez obie przeprawy samochodem.
- Przebieg misji z wymuszonym krokiem czasu zakończył się wynikiem `PORT_STORY_TEST PASS`. Oddzielny przejazd w czasie rzeczywistym zakończył się wynikiem `GROBLA_PROFILE PASS`. Odbiór sposobu prowadzenia i czytelności ulic wymaga obserwacji graczy w [#15](https://github.com/Hagrid862/GrandTheftAgent/issues/15) i [#19](https://github.com/Hagrid862/GrandTheftAgent/issues/19). Do następnych prób sprzętowych pozostają słabszy Mac, pusty cache urządzenia i profil w 1440p.
