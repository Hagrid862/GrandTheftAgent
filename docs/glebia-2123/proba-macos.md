# Port i Grobla na macOS

3 grudnia 2026 r. W samodzielnej grze Iga dwukrotnie doprowadziła sprawę Basi do przyjęcia odwołania. Raz miała klucze od Kordy, raz księga była już w Radiu Rysa. W obu przejściach na drzwiach widniało B-14, czytnik podawał B-41, a okienko wydało jedno potwierdzenie G-014. Po złożeniu wniosku garaż był dostępny po umowie z Kordą, a po audycji Rysy wciąż był zamknięty.

![Iga przy drzwiach B-14. Obok czytnik B-41 i polskie napisy rozmowy z Basią.](klatka-b14.jpg)

## Sprzęt i powtórzenie

Mac Studio, Apple M3 Ultra, 96 GB, macOS 27.3 (26C5056a). Unreal Engine 5.9.0, CL 60738873, Xcode 27.2 (27B52). Pakiet Mac Development z Metal SM6 zbudowano z czystej kopii rewizji `0718cca932171bcc26a69503f4ed9d36edb28ae8`. Do odtworzenia w katalogu projektu służy podane niżej polecenie.

    python3 Tools/build.py --drive-test --profile

Skrypt buduje edytor, generuje obie mapy, otwiera je ponownie, wykonuje próby edycji, pakuje grę i uruchamia testy w osobnych procesach. Opcja `--artifacts` pozwala wybrać katalog wyników. Ten przebieg zapisano lokalnie w `Builds/20261203-174536-7y7a_q_w`. Plik `result.json` zawiera wynik `passed` i ścieżkę do aplikacji. W katalogu są też pełne logi i osiem klatek z rozgrywki.

Kopię aplikacji przeniesiono poza katalog pakowania i otwarto przez macOS Launch Services z pustym profilem gry. Bez parametrów zmieniających tryb wyświetlania pojawiło się okno 1280 × 832 pkt z wczytaną mapą portu. Silnik zgłosił gotowość pierwszej sceny po 1,58 s. Po przywróceniu lokalnego profilu grywalna scena pojawiła się po 1,53 s. System rozpoczął polską kwestię Igi. Czas liczymy od inicjalizacji silnika. Obie próby korzystały z lokalnych pamięci podręcznych Metal.

Na tym stanowisku wcześniejszy profil gry miał zapisany pełny ekran. Podczas otwierania aplikacji silnik czekał na zakończenie zmiany trybu w macOS. W kopii lokalnego profilu zachowano poprzednie ustawienia, a grę przełączono na okno. Nowa instalacja domyślnie wybiera 1280 × 800. Jednorazowe uruchomienie w tym trybie opisuje [README](../../README.md).

## Dwie przeprawy przy 45 km/h

Furgon rusza spod warsztatu, przecina Most Solny i wraca do portu Mostem Wagi. Automat naciska klawisze jazdy oraz skrętu. W osobnym pomiarze czasu rzeczywistego samochód jedzie tę samą trasę dwukrotnie w jednym procesie. Rozdzielczość renderowania wynosi 1280 × 800. HUD i minimapa są widoczne. Pierwsze okrążenie zaczyna się po uruchomieniu gry, drugie korzysta z zasobów rozgrzanych przejazdem. Oba obszary pozostają w pamięci.

| Okrążenie | Klatki | Mediana | 95. centyl | 99. centyl | Maksimum | Szczyt pamięci procesu w próbkach |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Pierwsze | 2609 | 8,06 ms | 9,27 ms | 9,42 ms | 10,38 ms | 3516 MiB |
| Drugie | 2560 | 8,52 ms | 13,23 ms | 15,31 ms | 17,01 ms | 3551 MiB |

| Okrążenie | Czas na Solnym | Najdłuższa klatka na Solnym | Czas na Wagi | Najdłuższa klatka na Wagi | Największa prędkość |
| --- | ---: | ---: | ---: | ---: | ---: |
| Pierwsze | 2,24 s | 10,38 ms | 2,24 s | 9,44 ms | 45,0 km/h |
| Drugie | 2,24 s | 16,59 ms | 2,23 s | 16,92 ms | 45,0 km/h |

Czas przeprawy obejmuje 28 m między brzegami. Pomiar profilu rozpoczął się w nowym procesie, w którym pierwsza grywalna scena pojawiła się po 1,31 s. Oba okrążenia zmieściły się w budżetach z [planu M2 dla Stanu wody](stan-wody-plan.md). Dla tych dwóch dzielnic utrzymujemy oddzielne pakiety map i wspólne wczytanie przy starcie. Przed wykończeniem Targu powtarzamy próbę z pasażerami oraz przy przekraczaniu granicy ładowanej dzielnicy. Przekroczenie budżetu oznacza najpierw ograniczenie liczby aktywnych pojazdów lub detali i ponowny przejazd.

![Plan ulic wywołany klawiszem Tab podczas jazdy przez Most Solny. Biały punkt pokazuje położenie gracza nad kanałem.](klatka-mapa.jpg)

## Zachowanie map i misji

- Edytor zmienił położenie jednego elementu w porcie, zapisał dzielnicę i ponownie otworzył mapę. Zmieniła się suma SHA-256 pakietu portu. Suma Grobli pozostała zgodna z oryginałem. Osobna próba w Grobli dała wynik odwrotny. Przed pakowaniem skrypt przywrócił i sprawdził oba oryginały.
- Test fabuły przeprowadził Igę pieszo przez każdy z mostów w osobnym wariancie. Przy drzwiach sprawdził także furgon zasłaniający kamerę. W takiej sytuacji widok wraca nad ramię Igi. W trzecim przebiegu gracz przejechał przez obie przeprawy samochodem.
- Przebieg misji z wymuszonym krokiem czasu zakończył się wynikiem `PORT_STORY_TEST PASS`. Oddzielny przejazd w czasie rzeczywistym zakończył się wynikiem `GROBLA_PROFILE PASS`. Odbiór sposobu prowadzenia i czytelności ulic wymaga obserwacji graczy w [#15](https://github.com/Hagrid862/GrandTheftAgent/issues/15) i [#19](https://github.com/Hagrid862/GrandTheftAgent/issues/19). Do następnych prób sprzętowych pozostają słabszy Mac, pusty cache urządzenia i profil w 1440p.
