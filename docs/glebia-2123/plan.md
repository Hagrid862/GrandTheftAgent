# Jak zbudować „Na pusto”

Archiwalny plan przejścia od prototypu „Stan wody” do kampanii „Na pusto”. Kolejka techniczna M0–M7 znajduje się na GitHubie. [Obecna kampania Brzegowa](../brzegowo-2123/kampania.md) · [Scenariusz „Na pusto”](scenariusz.md) · [Analiza gier](analiza-gier.md) · [Plan prototypu i jego pomiary](stan-wody-plan.md)

## Co przenosimy do pierwszej próby

W prototypie „Stan wody” działają piesza Iga, furgon, oba mosty, rozmowy z polskimi i angielskimi napisami, interakcje i plan ulic pod Tab. Pakiet zawiera dwie misje o księdze i odwołaniu. W prototypie można już przejechać z dzielnicy oznaczonej na starej mapie jako „Basen Siedem” na Groblę. Pod nowe misje trzeba zaprojektować ciężarówkę z przewożoną łodzią, ruch ochrony po ustalonej trasie, slip i ludzi na barce. W pierwszej próbie barka stoi przy nabrzeżu. Wodowanie może być krótką animacją, ale przejazd, wybór drogi, uruchomienie radia i spotkanie z Maksem mają należeć do gracza. [Plan istniejących ulic](plan-ulic.svg) · [Wynik testu poprzedniego pakietu](proba-macos.md)

| Dzielnica | Dokąd jedzie gracz w nowej historii | Po co miałby wrócić z własnej woli |
| --- | --- | --- |
| Basen nr 7 | Aukcja i dwie bramy wyjazdowe. Przy następnej wizycie „Wanda” zasłania plac, który wcześniej było widać z wieży. | Kto został na aukcji rozpoznany, usłyszy swój pościg w cudzej transmisji. |
| Grobla | Slip Uli za Mostem Solnym, dawny dom Majewskich nad pralnią, na dachu przystanek autobusowy. | Pożyczyć auto, skończyć lekcję jazdy z ojcem Uli, sprawdzić, co zostało pod drzwiami warsztatu. |
| Stary Targ | Start wyścigu i estakada prowadząca na Koronę. Z tłumu pod estakadą widać, kto otworzył drogę łodziom. | Wziąć fuchę za gotówkę albo przygotować zabawkę do zawodów Marty. |
| Dolne Hale | Śniadanie w kabinie, dolna hala i basen przeładunkowy. | Wrócić po przepis, usiąść po pracy albo obejrzeć wodę spod peronu, po którym potem trzeba będzie biec. |
| Korona | Punkt Splotu, dyspozytornia Elżbiety i nabrzeże ruchomego pomostu. | Podczas licytacji jedzie tu korowód pojazdów. Z najwyższego piętra widać oba miejsca wysiadki. |

### Trasy kampanii

Na [planie Brzegowa](plan-brzegowa.svg) Basen nr 7 leży na zachodnim brzegu, Grobla na wschodnim, a Korona zamyka kanał od północy. Poniżej są połączenia potrzebne do misji. Pierwsze dwie drogi gracz poznaje podczas ucieczki. W finale pokonuje ten sam odcinek z pełną barką pracowników na holu.

```mermaid
flowchart LR
    A["Basen nr 7 · plac aukcyjny"] -->|plac Kanału 8 i Most Wagowy| G["Grobla · slip Uli"]
    A -->|niska reklama i Most Solny| G
    G -->|ulicą| T["Stary Targ · start wyścigu"]
    T -->|estakadą| K["Korona · pomost i dyspozytornia"]
    A -->|peronem| P["Dolne Hale · ostatni dźwig"]
    K -->|z pomostem| P
    P -->|za przesuwaną barką| F["Basen zewnętrzny · odprawa"]
    F -->|pierwszy postój| G
    G -->|drugi postój| D["stocznia pływająca „Gryf” · odpłynięcie za falochron"]
    F -->|prywatny fracht| M["Wyjście w morze"]
```

## Poza pięcioma dzielnicami

| Rejon | Pierwsza podróż | Co zmienia powrót |
| --- | --- | --- |
| Falochron | Holowanie pływających wagonów w G035. Od strony miasta są osłonięty basen i kino, po przeciwnej stronie zaczyna się otwarta woda. | W G093 z tego samego niskiego pokładu widać trzy oferty. Wyjście Mazura prowadzi za falochron, pozostałe dwie trasy wracają do miasta. |
| Wyspy Solne | Od G049 można płynąć z publicznej przystani przez postój przy latarni do sanatorium Doroty. Na miejscu są rynek na promach i domy przylegające do estrady. | Na lądowisku pierwszego pasażerskiego kursu Iga wybiera, czy oddać kobiecie własny samochód. Wieczorem można tu wrócić na koncert przy światłach sceny lub latarkach widzów. |
| Kolej Nadbrzeżna | Za sanatorium szlak przechodzi w tor dla drezyny i odsłaniany przy niskiej wodzie peron. Gracz najpierw ogląda nastawnię na piechotę. | Po podniesieniu wody zegar wyznacza zakręt przy holowaniu estrady. Dawna kolej bagażowa wiedzie z powrotem nad pralnię i targ. |
| Baza paliwowa | Z Wysp biegnie stary wiadukt serwisowy dla aut. Łodzią dopływa się osłoniętym przejściem między wyspami. W G056 oba szlaki spotykają się przy pływającym garażu Mazura. | Można wrócić na próbę aut z Natalią. Stąd płyną dostawy do rafinerii. Właściwa rafineria, do której popłynie stocznia, jest o wiele dalej. |

Droga z centrum do bazy przez wyspy i powrót na Groblę tworzą jedną pętlę. Na estakadzie gracz ogląda nastawnię z góry, przy niskiej wodzie może zejść na jej peron, a przy wysokiej widzi z holownika już tylko zegar.

```mermaid
flowchart LR
    Miasto["Grobla i Basen nr 7"] -->|rejs przez latarnię| Wyspy["Wyspy Solne"]
    Wyspy -->|drezyna i przejście piesze| Kolej["Kolej Nadbrzeżna"]
    Kolej -->|kolejka bagażowa| Miasto
    Wyspy -->|droga serwisowa albo zatoka| Garaz["Baza paliwowa"]
    Garaz -->|prywatny fracht| Falochron["Falochron i osłonięty basen"]
    Falochron -->|powrót na przystań| Miasto
```

## Ile gry projektujemy

Jedno przejście od aukcji do wybranego epilogu ma zająć 100 godzin. Dotychczasowym G001–G096 przypisaliśmy 24 godziny. Kolejne 76 godzin przypada na nowe misje w tych samych ośmiu rozdziałach. W pobocznych historiach 10 godzin przypada na P001–P048, 120 na dłuższe miejskie serie i 120 na wyprawy w region. Każdy odcinek dostał opis czynności gracza i budżet minut. Rzeczywisty czas ustalą dopiero próby gry. [Scenariusz na 350 godzin i zasady pomiaru](rozszerzenie/README.md) · [Arkusz misji PL/en-US](en/missions.csv)

Na początku tygodni gracz spotyka na slipie rodzinę i kontrahentów. Rozdziały I–V wpuszczają go dalej w region. Od piątkowej odprawy w VI ciężar wraca na port. Zapis „Przed piątkowym promem” zachowuje stan przed G061 dla krótkich historii, miejskich zleceń i wypraw w region. Drugi zapis, „Przed wyjściem”, zachowuje miasto po G084 do rozegrania soboty i innych finałów. Powrót do jednego z tych momentów nie nadpisuje zakończonego epilogu.

## Kolejność robót

| Próba | Co dostaje gracz | Kiedy rozbudowywać dalej |
| --- | --- | --- |
| Pierwsza sesja, G001 i G002 | Aukcja i ucieczka, dwie ceny skrętu, wodowanie, normalny prom, spotkanie z Maksem i Agnieszką. | Dwie drogi dowożą gracza do tego samego spotkania. Gracz pamięta po spotkaniu imię co najmniej jednej osoby i wie, po co takiej osobie potrzebny jest pomost. |
| Rozdziały I–II | Powtarzalny przejazd przez oba mosty, jedna wspólna baza, wyścig G022 i trzy drogi do zasobnika w G023. | Przegrana nie zamyka historii. Po wczytaniu stan wozu, wyłączność Sawickiego i zarobek wciąż odpowiadają przebiegowi zawodów. |
| Rozdziały III–IV | Warsztat z pracą na dwóch stanowiskach, próbny basen i oba wykonania skoku G045. | Gracz może skończyć skok na lądzie i wodzie. W zapisie znajduje się pojedynczy pomost. Dziedziczone skutki umowy z Sawickim nie blokują żadnej trasy. |
| Regionalne podróże z V | Kurs z płacącymi pasażerami, drezyna, ta sama nastawnia na piechotę i spod ciężkiego holu, bazę paliwową. | Po powrocie na łódź gracz rozpoznaje zakręt z wcześniejszego spaceru. Pojazdy, pieniądze i osoby na pokładzie zachowują stan przy przejściu między rejonami. |
| Piątek i sobotni ranek, VI–VII | G061 na zwykłym przystanku, G067–G068 na poruszającej się barce, trzy stanowiska przy radiu, całonocna praca i odprawa. | Obie role przy dźwigu da się rozegrać od zapisu. Spóźniona próba daje inne dojście. Po przerwie w G082 trzy wizyty można dokończyć w każdej kolejności. |
| VIII i epilogi | Pełny manewr, możliwość odwrotu przed przyjęciem liny i trzy odmienne ostatnie zmiany. | Połączenie finału, stanu lawety i umowy z Martą zgadza się po wczytaniu. Na ekranie pasażerów w każdej wersji zostaje 29 plus 17, a Maks figuruje osobno. |
| Historie poboczne P, U i R | Najpierw jedna krótka historia od początku do końca, potem po jednej pełnej serii miejskiej i regionalnej. | Zignorowanie wszystkich przysług pozwala ukończyć finał. Przerwaną serię można podjąć po napisach od ostatniego ukończonego odcinka. Stan epilogu przeżywa ponowne uruchomienie gry. |

Najdroższe próby to równoległy pościg samochodu i barki, przeładunek z dwóch grywalnych pozycji oraz prowadzenie ciężkiego holu na zalanej kolei. Każdą trzeba zmierzyć osobno na docelowym sprzęcie, zanim powstaną finalne tłumy i oprawa. Chwilowe zasłonięcie barki przez estakadę ma być czytelne także przy polskich napisach. Stare pomiary furgonu dotyczą wyłącznie poprzedniej wersji portu.

## Co sprawdzić z ludźmi

W pierwszej próbie trzy osoby osobno otrzymują tylko polecenie „Zacznij zmianę i graj do rozmowy przy barce”. Zanotować, kiedy każda zauważyła, że to kradzież, ile razy poprawiała skręt i gdzie szukała miejsca na wózek Agnieszki. Dwie z trzech powinny umieć wyjaśnić, dlaczego Maks został na nocną zmianę i co utrudnia Agnieszce samodzielny przejazd. Przy późniejszej próbie G059–G063 zapytać te same osoby, kto odwołał prom i kto pierwszy powiedział pracownikom prawdę o powrocie.

Przed budową finałów sprawdzić drugą rzecz. Czy ktoś wybierze ofertę Elżbiety po usłyszeniu wszystkich warunków i umie wskazać osobę, która za nią zapłaci? Gdy wszyscy od razu identyfikują wygodny wariant bez kosztu, trzeba przejść ponownie sam epilog i pokazać skutki na nabrzeżu. W wariancie bez głosu napisy identyfikują osoby, w tym pasażerki przy radiu. Linę i dwie strefy zejścia muszą odróżniać też kształty i napisy. Dotychczasowe testy techniczne i reakcje recenzentów tekstu nie są sesjami graczy tego scenariusza.

Przed produkcją długiego festynu w IV warto sprawdzić, czy gracz po pokazie Patrycji pamięta jeszcze, po co załoga przyszła na licytację. W pierwszej próbie przechodzi od odkrycia dubla do kradzieży pomostu z przerwą na zapis i powrót. Przy aukcji na Wyspach sprawdzamy, czy po rozmowie w furgonie gracz rozpoznaje cztery stuknięcia przy pracującym parkingu, także z wyłączonym dźwiękiem i włączonymi napisami. W regionalnej poczcie pytamy po wyjściu na brzeg, kto poprowadzi następny kurs i co stało się z adresami mieszkańców. To trzy osobne próby grywalności dla nowych rozdziałów i przysług. [Przebieg i budżety prób](rozszerzenie/README.md)

## Miejsce w kolejce GitHuba

M0 utrzymuje odtwarzalne źródła i pakiet. W M1 trzeba przeprowadzić odrębną próbę nowego otwarcia. M2 dostaje materiał do prób mechanik i swobody w portowej misji. M3 ma ustalić, czy jazda, hol i przejście pieszo nadają się do użycia w kolejnych odcinkach. W M4 najpierw powstaje roboczy przebieg ośmiu rozdziałów z dojściem od G001 do G096, po sprawdzeniu najdroższych misji na odcinkach próbnych. Na tej podstawie zespół dobiera obsadę, liczbę lokacji do wykończenia oraz kolejność nagrań i produkcji pozostałych scen. M5 obejmuje m.in. porzucone przysługi i wznowienie gry. M6 wymaga prób kandydata z graczami na zatwierdzonym sprzęcie. M7 obejmuje wydanie i utrzymanie. [Założenia oraz zależności wcześniejszego planu M0–M7](stan-wody-plan.md) · [Scenariusz w kolejce produkcyjnej, #40](https://github.com/Hagrid862/GrandTheftAgent/issues/40)
