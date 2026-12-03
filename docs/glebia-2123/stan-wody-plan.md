# Plan produkcji Stanu wody

Archiwum planu poprzedniego prototypu. Aktualna kampania ma [osobny plan](plan.md).

[Scenariusz Stanu wody](stan-wody-scenariusz.md) · [Atlas](atlas.html) · [Próba na macOS](proba-macos.md) · [Kolejka na GitHubie](https://github.com/Hagrid862/GrandTheftAgent/issues)

## Co powstaje

Jednoosobowy kryminał TPP o mechaniczce, która ma czas do soboty o szóstej, żeby ustalić, kto zapłaci za odwadnianie jej dzielnicy. Rok 2123 widać w czytniku B-14, w biurze koncesji i w tym, jak mieszkańcy posługują się starym radiem, papierem i współdzielonymi pojazdami. Ruch pieszy, swobodna jazda, krótkie przysługi po drodze i konsekwencje wyborów wyznaczają rytm ulic. Głębia, jej postacie, przedsiębiorstwa i fabuła powstają na potrzeby tej gry.

Docelowy projekt obejmuje 12 misji głównych, trzy wątki poboczne, pięć dzielnic i trzy finały. Cel projektowy to 3–4 godziny pierwszej kampanii i 30–50 minut dodatkowej gry. Te czasy wymagają pomiaru na roboczej ścieżce M4.02. Pierwszą platformą jest macOS na Apple Silicon z klawiaturą i myszą. Gra ma działać lokalnie. Zakupy i dystrybucja publiczna pozostają osobnymi decyzjami projektu.

## Dzielnice i zasady budowy

![Plan dzielnic Głębi](plan-miasta.svg)

| Obszar | Kierunek, zadania i typ przestrzeni | Zestaw do wyprodukowania | Warunek odbioru obszaru |
| --- | --- | --- | --- |
| Basen Siedem | Południowy zachód. 01, 04, 06, 08. Nabrzeże daje szeroki łuk, hale skracają przejazd. | Warsztat z ruchomą bramą, kasa, wóz radiowy, terminal promowy, furgon i stare auto. | Obie trasy do hali przejezdne. Obaj odbiorcy osiągalni w jednej sesji przed decyzją. |
| Grobla | Południowy wschód. 02, 03, 05 i epilog. Osiedle z jedną osią pieszą, zegarem i wagownią. | Dwie odrębne przeprawy, galerie, domofon, parter pompy oraz późniejsze wnętrze B-14. | Pieszo widać obie tabliczki. Kierowca znajdzie powrót innym mostem. Osoba niewidząca barw rozpozna nazwy i symbole. |
| Targ Cewek | Wschód, powyżej Grobli. 03, 06, 08, 10. Ulica usługowa otacza halę. | Pętla, trzy przystanki, stoiska z protezami, świetlica, warsztat zastępczy, tramwaj. | Ten sam rozkład obsługuje nocny kurs i powrót na posiedzenie. Furgon ma miejsce na postój przy każdym przystanku. |
| Podszybie | Zachód, powyżej portu. 04, 07, 11, 12. Dawna kasa i głęboka dyżurka. | Magazyn kalek, odtwarzacz Jana, tor serwisowy, winda towarowa, korytarz ze znakami cofki. | Po opuszczeniu archiwum gracz umie wrócić pieszo do pozostawionego auta. Obiekty misji rozpoznają zapisany stan. |
| Korona | Wysoki brzeg na północy. 09, 11, 12. Dojazd serpentyną, ostatni odcinek pieszo. | Biuro Miry, makieta ulic, sala komisji, zatoka dla świadka i piesze połączenie z windą. | Każdy materiał dowodowy i każdy wariant świadka otwiera tę samą salę. Wyjście przed podpisem pozwala wrócić. |

Stały układ współrzędnych odcinka ma północ wzdłuż +X, wschód wzdłuż +Y i 100 jednostek Unreal na metr. Skala planu ulic odpowiada mapie w buildzie, plan pięciu dzielnic jest schematem. Port i Grobla zajmują prostokąt około 157 × 236 m wraz z kanałem. Planowane kolejne obszary mają własne pakiety. Docelową powierzchnię i liczbę wnętrz zatwierdzamy po drugiej misji wykorzystującej ten sam zestaw ulic.

![Plan grywalnych ulic z podziałką](plan-ulic.svg)

Most Wagi ma znak 7 i turkusowe poręcze. Most Solny ma napis LIS i bursztynowe poręcze. Wysokie zegary, stacje pomp oraz krechy po powodziach zastępują szereg identycznych neonów. W przyszłych dzielnicach kolor określa właściciela infrastruktury. Sygnały krytyczne mają również napis, numer lub kształt.

### Przejazdy i skróty pełnej kampanii

| Połączenie | Co gracz widzi przed skrętem | Kiedy i w jakim celu |
| --- | --- | --- |
| Basen Siedem ↔ Grobla, Solny | Bursztynowa brama z napisem LIS i warsztat za plecami | Obecny w buildzie. Dobra droga na południową stronę osiedla i pod zegar. |
| Basen Siedem ↔ Grobla, Wagi | Cyfra 7 ponad dachem auta i turkusowa poręcz | Obecny w buildzie. Północne połączenie z okienkiem odwołań. |
| Grobla ↔ Targ, Rampa Nocna | Widok na pętlę tramwajową i pomarańczowy kaseton protez | Plan od misji 03. Furgon ma dotrzeć z przystanku do B-14 w 45–60 s. |
| Port ↔ Podszybie, Tor Kasowy | Tory znikają w ceglanej hali, nad nimi tablica dawnych zmian | Plan od misji 04. Skraca przejazd z magazynów do archiwum. Cel 40–55 s. |
| Targ ↔ Podszybie, Estakada Cewek | Wózek dawnych sieci trakcyjnych nad placem targowym | Plan od misji 06. Alternatywny powrót auta Eli i objazd komisji. Cel 50–70 s. |
| Targ ↔ Korona, Serpentyna | Po każdym nawrocie wagownia jest o jedną kondygnację niżej | Plan od misji 09. Dojazd z pasażerem do zatoki komisji. Cel 70–90 s. |
| Podszybie ↔ Korona, Winda | Linę i licznik pięter widać z dyżurki | Plan od misji 11. Pieszy skrót dla świadka, furgon zostaje przy dolnej stacji. Cel przejścia 30–45 s. |

Czasy dla przyszłych połączeń są celami do próby w szarych bryłach. Czas na obu obecnych przeprawach mierzy osobny przejazd w zapakowanej grze.

## Misja reprezentatywna dla M2

Dwie tabliczki zaczynają się po każdym zakończeniu Martwej zmiany. Gracz dostaje wezwanie Basi. Wybiera przeprawę, może zjechać na drugi brzeg, zgubić cel i odszukać go na planie ulic. Wysiada przy okienku, słyszy osobną pierwszą rozmowę dla każdego właściciela księgi, odczytuje tabliczki pod zegarem i wraca złożyć odwołanie. Kiosk wydaje jeden numer G-014. Dalsza eksploracja pozostaje dostępna. Spis kwestii i skutków zawiera rozdział 02 scenariusza.

| Element | Do czego służy w tej misji | Próba |
| --- | --- | --- |
| Furgon, kamera, piesze wejście w zasięg | Zmiana skali przy dojeździe i odczycie | Wyjazd spod warsztatu, przejazd przez oba mosty, próba obsługi okna z siedzenia, wysiadanie. |
| Dwa pakiety map i dwie bramy mostów | Powrót do portu z innej strony | Powtórzyć trasę w paczce Mac. Zmienić i ponownie otworzyć punkt w każdej dzielnicy. Hash drugiej mapy ma się zgadzać. |
| Zegar, napis B-14, okienko, oznaczenie dróg | Odejście od celu i samodzielny powrót | Po pierwszej rozmowie pozwolić graczowi wybrać inną drogę. Obserwator nie wskazuje B-14. |
| Dialog domofonu, głos kiosku, dowód na HUD, napis potwierdzenia | Zrozumienie różnicy B-14/B-41, granic zgody Basi i statusu wniosku | Przy wyciszonym głosie przejść sprawę i własnymi słowami wyjaśnić decyzję kiosku. |
| Stan sprawy w trybie gry, osobny stan księgi | Wyjazd podczas sprawy, ponowienie E, oba zakończenia prologu | Po złożeniu wniosku powtórzyć E. Garaż i antena zachowują poprzedni stan. R przywraca początek. |

Na próbę przewidziano do 16 godzin pracy na szarą wersję M2, poprawki i powtórną próbę. W tym 4 godziny na poprawki po sesjach. Nowe wydatki 0 zł. Jeśli kierowcy gubią się na jednym skrzyżowaniu, najpierw zmieniamy widok i znak. Jeśli nie rozumieją odmowy, przepisujemy odpowiedź kiosku i ponawiamy próbę ze świeżą grupą. Po wyczerpaniu limitu utrzymujemy dwie dzielnice i jedną misję na Grobli, a produkcja Targu czeka na decyzję z #23.

Na M2 przyjęto ciągłość celu w jednej sesji, bez zapisu na dysk i bez wznawiania po zamknięciu aplikacji. Marsz i odjazd zachowują etap. R jest świadomym restartem. Obie dzielnice są załadowane w pamięci. Próbę wyładowania i odtworzenia instancji, osobne sloty oraz migrację starszego zapisu planujemy w #25, #26 i #29. Do wydania wymagane są trwały zapis po misji, bezpieczne wznowienie po przerwaniu zapisu oraz trwałe ustawienia głośności, napisów i sterowania.

## Odbiór techniczny i próby z ludźmi

Referencja M2 to Mac Studio M3 Ultra, 96 GB, 1280 × 800, Metal, Development i ustalone światło zmierzchowe. Zakres symulacji na tym etapie to jeden prowadzony furgon, cztery postacie prologu i dwa głosy przy terminalach. Miasto M2 nie wymaga ruchu ulicznego AI. Nocny kurs z pasażerami jest pierwszą próbą symulacji dla M3. Pozostałe platformy wymagają odrębnego sprzętu i odbioru.

Próba wydajności zawiera dwa przejazdy tą samą trasą w jednym nowym procesie. Spod warsztatu furgon przejeżdża przez Most Solny, mija ulicę pod wagownią i wraca do portu przez Most Wagi. Pierwszy przejazd ma świeży stan procesu i istniejące lokalne cache Metal, drugi jest powtórką w tym samym procesie. Napisy i minimapa są włączone. Pomiar korzysta z czasu rzeczywistego między tickami bez wymuszenia 60 Hz. Odczyty obejmują p50, p95, p99, maksimum, najgorszą klatkę na każdej przeprawie i próbkowane użycie pamięci procesu. Cel roboczy to p50 do 16,7 ms, p95 do 25 ms, brak przekroczenia 100 ms na każdej przeprawie i szczyt pamięci procesu poniżej 4 GiB. Osobno mierzymy start nowego procesu. Cel użytkowy to sterowalna scena w 12 s. Testy z wymuszonym krokiem czasu służą do kontroli przebiegu misji. Zimny cache urządzenia, pełnoekranowe 1440p i słabszy Mac pozostają odrębnymi pomiarami przed decyzją M3.

Po trzy nowe osoby na roboczy układ i na powtórkę po dopracowaniu. Co najmniej jedna rzadko gra na klawiaturze, co najmniej jedna używa napisów jako głównego źródła dialogu. Ważna próba zaczyna się w nowym procesie. Każda osoba ma do 15 minut bez ustnych podpowiedzi. Zapisujemy czas do pierwszego samodzielnego skrętu, odjazd od celu, sposób powrotu, nieudany manewr, pomoc, zrozumienie pomyłki i spontaniczny wybór dalszej aktywności. Po misji pytamy, czy lokal Basi już odzyskał ochronę i kto utrzymuje odmowę. Najpierw zapisujemy czynności, potem komentarz gracza.

Co najmniej dwie osoby z trzech mają samodzielnie odnaleźć klatkę i okienko, ukończyć odwołanie, wskazać drugą drogę oraz wyjaśnić, co władza operatora w ramach koncesji oznacza dla Basi. Dwie powinny z własnej inicjatywy pojechać dalej lub spróbować innego wyboru. Po utracie stanowiska przed poznaniem sceny można powtórzyć sesję. Po odkryciu trasy potrzebny jest nowy uczestnik. Jeśli dwa wyniki wskazują różne miejsca utknięcia, zapisujemy oba i ponawiamy próbę przed zwiększaniem zakresu. Dotychczasowy protokół M1 pozostaje w [#15](https://github.com/Hagrid862/GrandTheftAgent/issues/15).

### Karta obserwatora dla #19, #20 i #22

Na początku powiedz tylko „Zagraj do chwili, w której uznasz, że sprawa Basi jest załatwiona. Możesz po drodze robić inne rzeczy”. Zegar rusza przy pierwszym ruchu Igi na Grobli. Zanotuj wybraną przeprawę, pierwszy punkt rozpoznany z ulicy, miejsce zawrócenia i chwilę, w której gracz ponownie trafił do okienka. Osobno zaznacz użycie Tab i prośbę o pomoc. Po zakończeniu pozwól graczowi pokazać, dokąd chce pojechać.

Przy próbie sterowania poproś o zaparkowanie przy wagowni, wyjście na chodnik i powrót innym mostem. Jeśli furgon stanie zbyt blisko ściany, zapisz, czy gracz odczyta podpowiedź, poprawi pozycję i sam wysiądzie. Próg dla klawiatury i myszy to dwa samodzielne manewry na trzy osoby, każdy w najwyżej dwóch podejściach. Zapisz pierwszą przyczynę przerwania manewru słowami gracza. Przy zmianie urządzenia próbę trzeba powtórzyć.

Osobie korzystającej głównie z napisów zaproponuj, by przygotowała dźwięk do gry tak, jak lubi. Obserwuj, czy sama znajduje wyciszenie głosu. Przy drzwiach zapisz, czy odczyta oba numery, a przy okienku, czy rozpozna status G-014. Do raportu wpisz ustawienie, cytat i wynik oddzielnie. Puste pole oznacza brak obserwacji.

## Kolejka od prototypu do premiery

Numery poniżej odpowiadają istniejącym zgłoszeniom GitHuba. Każdy próg oznacza decyzję o następnym wydatku pracy. Wcześniejszy projekt literacki służy do prób i kosztorysu. Nagrania całej obsady oraz produkcja finalnych dzielnic zaczynają się po przyjęciu przejścia roboczego.

| Etap i zgłoszenia | Kolejność i konkretna praca | Warunek następnego etapu |
| --- | --- | --- |
| M0, #1–10 | Repozytorium i narzędzia Unreal, odtwarzalne pakowanie i import. Technik utrzymuje lokalny build Mac. W #3 zostaje próba hostowanego LFS i decyzja o limicie. #10 odbiera całość. | Po świeżej kopii można zbudować grę. Odbiór pełnego M0 wymaga także dowodu z #3. |
| M1, #11–15 i #75 | Wizja, projekt sesji, robocze ulice i prolog mają działający build. W #15 obserwator prowadzi pierwsze trzy niezależne sesje, zapisuje moment decyzji i chęć dalszej gry. | Decyzja o pętli na podstawie zachowania uczestników. |
| M2, #16–23 | #16 ustala poniższe limity. #17 mierzy oba brzegi. #18 przekazuje scenariusz i lokacje. #19 sprawdza zgubienie trasy i powrót. #20 odbiera furgon i ruch pieszy. #21 wiąże cele, odwołanie i zachowanie stanu. #22 odbiera sygnały, napisy i głos. #23 zestawia pomiary z dwiema rundami sesji. | Obie ścieżki 01→02 i obie przeprawy przechodzą w pakiecie. Wyniki na sprzęcie i z ludźmi mieszczą się w progach albo istnieje sprawdzona poprawka. |
| M3, #24–32 | W #24 powstaje misja 03 na Targu. #25 próbuje ładowania przez granicę. #26 ustala identyfikatory mieszkań, rozmów, pojazdów i misji. #27 dodaje jeden kurs z pasażerami. #28 mierzy utworzenie drugiego przystanku z tych samych danych. #29 sprawdza zapis w nowym procesie i migrację. #30 włącza test wyboru księgi, kwitu i kursu po wczytaniu. #31 odtwarza samodzielny pakiet od briefu do builda. #32 akceptuje rozmiar i prognozę. | Druga misja korzysta ze wspólnego systemu i własnych danych. Ładowanie nie powiela kwitu, ludzi ani pojazdu. Limit próbny 24 godziny z jedną poprawką. Jeśli przystanek wymaga zmian we wszystkich systemach, najpierw upraszczamy kontrakt misji. |
| M4, #33–35, #65, #68, #36–38 | W #33 przygotować paczki z tabeli niżej. Zbudować robocze połączenia i minimalną symulację (#65, #68). Partie z #34 i #35 mierzą czas od szarych brył do sceny 04 i jednego bloku docelowego. W #36 przejść 01–12. W #37 utrzymać tę trasę po każdej integracji. #38 przelicza prognozę, zanim powstaną finalne dzielnice. | Wszystkie trzy finały dają się ukończyć. Pominięcie każdego wątku pobocznego pozwala dojść do posiedzenia. Jest zmierzony koszt misji, dzielnicy i poprawki po sesji. |
| M4, #39–48, #66–67 i #69–70 | #39 i #66 odbierają jeden docelowy odcinek. #40 zamyka teksty po próbach. #41 wdraża misje z osobnym odbiorem. #42 produkuje pojazdy i postacie. #43 oraz #69 mierzą ruch na Targu. #67 i #70 rozwijają pełną sieć i gęstość dopiero po pomiarze. #44 integruje postęp i interakcje, #45 audio, #46 ustawienia, #47 polskie napisy i przekaz do lokalizacji. #48 odbiera ukończoną ścieżkę. | Grafika każdego obszaru ma punkt odniesienia i czas klatki. Każda kwestia ma mówcę, adresata, kontekst i identyfikator. Zapis ze środka aktu prowadzi do poprawnego epilogu. |
| M5, #49–53 | Tester buduje macierz w #49. #50 obejmuje pominięte przysługi, cofnięcie zgody, powrót do auta i przerwanie zapisu. #51 zamyka błędy blokujące. #52 mierzy 90-minutową jazdę i pamięć po trzech zmianach dzielnicy. #53 odbiera alfę. | Sześć kombinacji księgi i finału przechodzi od zapisu i w nowej grze. Brak utraty postępu po zwykłym zamknięciu. |
| M6, #54–60 | #54 prowadzi zewnętrzne sesje. #55 testuje czystą instalację i aktualizację na zatwierdzonym sprzęcie. #56 sprawdza napisy, sterowanie, kontrast i tekst po zmianie języka. #57 przegląda prawa do artów, dźwięku i dystrybucji. #58 pakuje kandydata z wersją i sumą kontrolną. #59 ćwiczy aktualizację i powrót do poprzedniego pakietu. #60 podpisuje wynik. | Można zainstalować kandydata i zachować stary zapis. Wymagania platformy oraz zakres polskiej wersji są sprawdzone na konkretnym buildzie. |
| M7, #61–64 | Po decyzji wydawniczej #61 publikuje przyjęty pakiet. #62 zbiera odtwarzalne zgłoszenia. #63 wydaje pierwszą konieczną poprawkę po trasie regresji i próbie migracji. #64 przekazuje instrukcję odtworzenia buildu, zapisy testowe i odpowiedzialność za utrzymanie. | Właściciel może odtworzyć wydanie, odnaleźć właściwy kod i bezpiecznie dostarczyć aktualizację. |

### Paczki kampanii i kolejność integracji

| Paczka | Materiał i zależności | Co otwiera recenzent w grze |
| --- | --- | --- |
| Port i Grobla | 01–02. Dwóch odbiorców, dwa mosty, jedna sprawa. Punkt wyjścia dla #19 i #21. | Garaż zamknięty lub otwarty po powrocie. W każdym wariancie jedno potwierdzenie G-014. |
| Nocny kurs | 03 oraz Targ w szarych bryłach. Przystanek, wejście pasażera, powrót. Zależy od próby ruchu i zapisu #24–30. | Jeden dodatkowy pasażer bez danych osobowych. Objazd prowadzi do tego samego końca trasy. |
| Kasa i pompy | 04–05, Podszybie i parter B-14. Wymaga rozkładu oraz systemu oględzin. | Da się odczytać podpis bez głosu i dopasować przebieg bez rozróżniania kolorów. |
| Auto i głos | 06–08, samochód Eli, odtwarzacz i trzy głośniki targu. Zależy od odbioru zapisu decyzji i autoryzacji wypowiedzi. | Obie lokalizacje auta są spójne. Prywatne nazwisko Basi nie trafia do publicznego montażu. |
| Cena | 09–10, pierwszy pokój w Koronie, hala po zamknięciu. Wymaga wskaźników w makiecie oraz listy dyżurów. | Dwa różne kontrakty są gotowe do przedstawienia. Obciążenia opisano przed wyborem. |
| Posiedzenie | 11–12, sala i trzy miejsca poranka. Korzysta z całej trasy dowodowej, księgi i wyboru świadka. | Gracz może odejść od stołu, wrócić i podpisać. Po finale zachowuje jeden garaż albo jedno nagranie. |
| Ludzie po drodze | Danka po 03, córka Eli po 06, odsłuch po 08. Każda historia jest osobno wyłączalna. | Odbiór po pominięciu wszystkich trzech i przy ukończeniu na różnych etapach. |

### Nakład, odpowiedzialność i cięcia

Do #32 są to pułapy decyzyjne, nie terminy wydania. Wstępny koszt dalszych prac w osobotygodniach przy jednym doświadczonym twórcy pełnoetatowym: M3 do 1 tygodnia na próby, robocze 03–12 i połączenia 6–10, wykończenie dzielnic i misji 12–20, alfa 3–5, beta 3–5, przygotowanie wydania i pierwsza obsługa 1–2. Rezerwa na regresje i poprawki treści wynosi 25% po pomiarze pierwszej partii. To zakres dla kompaktowej gry z modułowymi ulicami, jednym głównym pojazdem i przewagą tekstu nad kosztownymi scenami filmowymi. Data premiery zależy od czasu rzeczywiście zmierzonego w #35 i #38.

Autor scen odpowiada za kwestie, zgodę świadków i ciągłość. Level designer odbiera dojazdy i odjazdy z perspektywy klawiatury oraz kamery pieszej. Programista utrzymuje interakcje, stany świata, zapis i procedurę budowania. Tester prowadzi regresję po obu odbiorcach księgi i trzech finałach. Jedna osoba może pełnić wszystkie te role, ale niezależne sesje z nowymi graczami wymagają osobnych uczestników.

Gdy koszt urośnie, w pierwszej kolejności ograniczamy liczbę wnętrz Targu i gęstość ruchu w godzinach szczytu. Następne cięcie dotyczy rozbudowanych modeli pojazdów w tle. Zachowujemy fizyczną różnicę między B-14/B-41, dwie przeprawy, prawo do odejścia od rozmowy i sześć kombinacji zakończeń. Jeśli koszt pojedynczej dopracowanej sceny przekroczy dwukrotność próbki z #35, wybieramy ponowne użycie istniejącego wnętrza i mierzymy nową wersję przed powieleniem.

### Regresja fabuły i danych

Każdy cel otrzyma stabilny identyfikator, np. `appeal.read_plate`. W trwałym zapisie przechowujemy odbiorcę księgi, etap sprawy, zgodę na publikację, złożone dowody, stan trzech przysług i finał. Stan bramy, radia i rekwizytów wynika z decyzji. Przy wczytaniu odtwarzamy istniejący kwit, zamiast przyznawać nagrodę ponownie. W #29 trzeba utrzymać próbki z poprzednich formatów oraz próbę odczytu po przerwanym zapisie.

Dla każdego finału testujemy właściciela księgi Korda/Rysa i czynność w epilogu. Na tych samych zapisach sprawdzamy pominięcie przysług, inną kolejność opcjonalnych rozmów i nieobecność głosu. Przy każdym nowym kwicie zapisujemy, komu wolno go zobaczyć. To chroni również spójność dialogów w radiu.
