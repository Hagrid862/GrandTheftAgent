# Jak zbudować „Na pusto”

To plan przejścia od działającego prototypu „Stan wody” do nowej kampanii. Kolejka techniczna M0–M7 pozostaje na GitHubie. [Nowy scenariusz](scenariusz.md) · [Analiza gier](analiza-gier.md) · [Poprzedni plan i jego pomiary](stan-wody-plan.md)

## Co przenosimy do pierwszej próby

W prototypie działają piesza Iga, furgon, oba mosty, rozmowy z polskimi napisami, interakcje i plan ulic pod Tab. Pakiet zawiera dwie misje o księdze i odwołaniu. Mapa portu pozwala już poprowadzić gracza z Basenu Siedem na Groblę. Pod nowe misje trzeba zaprojektować ciężarówkę z przewożoną łodzią, ruch ochrony po ustalonej trasie, slip i ludzi na barce. W pierwszej próbie barka stoi przy nabrzeżu. Wodowanie może być krótką animacją, ale przejazd, wybór drogi, uruchomienie radia i spotkanie z Maksem mają należeć do gracza. [Plan istniejących ulic](plan-ulic.svg) · [Wynik testu poprzedniego pakietu](proba-macos.md)

| Dzielnica | Dokąd jedzie gracz w nowej historii | Po co miałby wrócić z własnej woli |
| --- | --- | --- |
| Basen Siedem | Aukcja i dwie bramy wyjazdowe. Przy następnej wizycie „Niedziela” zasłania plac, który wcześniej było widać z wieży. | Kto został na aukcji rozpoznany, usłyszy swój pościg w cudzej transmisji. |
| Grobla | Slip Uli za Mostem Solnym, dawny dom Lisów nad pralnią, na dachu przystanek autobusowy. | Pożyczyć auto, skończyć lekcję jazdy z ojcem Uli, sprawdzić, co zostało pod drzwiami warsztatu. |
| Targ Cewek | Start wyścigu i dwie odnogi Korony. Z tłumu pod estakadą widać, kto otworzył drogę łodziom. | Wziąć fuchę za gotówkę albo przygotować zabawkę do zawodów Toli. |
| Podszybie | Śniadanie w kabinie, dolna hala i basen przeładunkowy. | Wrócić po przepis, usiąść po pracy albo obejrzeć wodę spod peronu, po którym potem trzeba będzie biec. |
| Korona | Punkt Splotu, dyspozytornia Miry i nabrzeże ruchomego pomostu. | Podczas licytacji jedzie tu korowód pojazdów. Z najwyższego piętra widać oba miejsca wysiadki. |

### Trasy kampanii

Na [planie miasta](plan-miasta.svg) Basen Siedem leży na zachodnim brzegu, Grobla na wschodnim, a Korona zamyka kanał od północy. Poniżej są połączenia potrzebne do misji. Pierwsze dwie drogi gracz poznaje podczas ucieczki. W finale po raz pierwszy pokonuje ten sam odcinek wody z ludźmi na holu.

```mermaid
flowchart LR
    A["Basen Siedem · plac aukcyjny"] -->|plac Błysku i Most Wagi| G["Grobla · slip Uli"]
    A -->|niska reklama i Most Solny| G
    G -->|ulicą| T["Targ Cewek · start wyścigu"]
    T -->|estakadą| K["Korona · pomost i dyspozytornia"]
    A -->|peronem| P["Podszybie · ostatni dźwig"]
    K -->|z pomostem| P
    P -->|za przesuwaną barką| F["Basen zewnętrzny · odprawa"]
    F -->|pierwszy postój| G
    G -->|drugi postój| D["Suchy Dok · odpłynięcie za falochron"]
    F -->|prywatny fracht| M["Wyjście w morze"]
```

Przybliżony czas projektowy to trzy godziny na 12 misji przy pierwszym przejściu, plus czas dobrowolnie spędzony w mieście. Do pomiaru służy prototyp z graczem. Rozmiar pięciu dzielnic i ruch uliczny zależą od czasu przejazdu, widoczności i pomiarów sprzętowych. Wczesne wyniki z poprzedniego portu pozwalają wybrać trasę kontrolną. Po dodaniu ciężarówki z łodzią trzeba zmierzyć ją od nowa.

## Kolejność robót

| Odcinek | Pierwsze wykonanie w grze | Warunek odbioru |
| --- | --- | --- |
| 01–02, dwie dzielnice | Aukcja, samodzielny wyjazd załadowanym ciągnikiem, dwa skutki ucieczki, głos brata, odmowa zejścia z barki. | Po obu drogach gracz podejdzie do trapu. Po dwóch kolejnych interakcjach odmowa i stan pościgu pozostają spójne. Gracz potrafi powiedzieć, dlaczego rodzeństwo chce czego innego. |
| 03–04, wyścig i kuchnia | Jeden obieg przez oba mosty. Trzy drogi do zasobnika i rozmowa o prawdzie. | Można przegrać i kontynuować przez zastaw. Jeśli pojazd zostawiono u pośrednika, w 07 do przekazania pozostaje kwit. |
| 05–06, Splot i skok | Stan dłoni Toli, dwie drogi kradzieży pomostu, droga lądowa i grywalny odbiór od wody. Najpierw sprawdzić sterowanie łodzią na jednym basenie. | Obie trasy dają pomost. Tester opisze różnicę w tym, co sam robił, oraz rozpozna, kto zapłaci za przysługę. |
| 07–08, obiad i przenosiny | Posiłek na pokładzie, powrót ze sprawą opasek, pościg wzdłuż przesuwanej barki i przeładunek. | W 08 role przy dźwigu zależą od tego, kto w 04 powiedział Toli o zadatku. Powtórzenie sceny nie daje drugiej kopii pomostu. |
| 09–10, słowo Miry i trzy wizyty | Konkretna oferta dwóch postojów i płac, spotkanie z kupcem, niezależne głosy ludzi, ustawienie warunków finału. | Sześć kolejności wizyt w 10 daje te same trzy dostępne decyzje. Przed wypłynięciem każda z ofert ma cenę widoczną dla gracza. |
| 11–12, cumowanie i trzy poranki | Jeden basen z dwoma brzegami, możliwość odwrotu do potwierdzenia, osobna grywalna scena dla każdego zakończenia. | Połączenie finału, wcześniejszej umowy z Tolą i stanu auta ma się zgadzać po ponownym wczytaniu. Jedna osoba musi też przejść całość z pominięciem wszystkich przysług. |

Najdroższe próby to widoczny z samochodu ruch barki i prowadzenie holownika. Do wczesnego testu wystarczy ruch po oznaczonych odcinkach basenu i zmienne obciążenie przy manewrze. Jeśli fala zasłania ludzi lub trudno ocenić odległość, upraszczamy ruch wody, powiększamy najazd i powtarzamy próbę. Film zamiast grywalnej decyzji przy burcie nie sprawdzi, czy gracz rozumie odmowę brata.

## Co sprawdzić z ludźmi

W pierwszej próbie trzy osoby osobno otrzymują tylko polecenie „Zacznij zmianę i graj do rozmowy przy barce”. Zanotować, kiedy każda zauważyła, że to kradzież, ile razy poprawiała skręt, czy po rozmowie spróbowała zabrać samego Maksa i kogo potrafi wskazać poza nim. Dwie z trzech powinny umieć wyjaśnić własnymi słowami, dlaczego Maks został. Co najmniej jedna powinna chcieć wrócić do Toli z pytaniem lub własnym pomysłem. Jeśli widzą wyłącznie misję odbioru pasażera, poprawić działanie brata przy trapie oraz ustawienie ludzi, zanim powstaną dalsze rozdziały.

Przed budową finałów sprawdzić drugą rzecz. Czy ktoś wybierze ofertę Miry po usłyszeniu wszystkich warunków i umie wskazać osobę, która za nią zapłaci? Gdy wszyscy od razu identyfikują wygodny wariant bez kosztu, trzeba przejść ponownie sam epilog i pokazać skutki na nabrzeżu. W wariancie bez głosu napisy identyfikują osoby, w tym pasażerki przy radiu. Linę i dwie strefy zejścia muszą odróżniać też kształty i napisy. Dotychczasowe testy techniczne i reakcje recenzentów tekstu nie są sesjami graczy tego scenariusza.

## Miejsce w kolejce GitHuba

M0 utrzymuje odtwarzalne źródła i pakiet. W M1 trzeba przeprowadzić odrębną próbę nowego otwarcia. M2 dostaje materiał do prób mechanik i swobody w portowej misji. M3 ma ustalić, czy jazda, hol i przejście pieszo nadają się do użycia w kolejnych odcinkach. W M4 najpierw powstaje grywalny, roboczy przebieg 01–12. Dopiero po nim zamknięcie dialogów, wersje do nagrań, dzielnice w docelowej oprawie i wszystkie odmiany finałów. M5 obejmuje m.in. porzucone przysługi i wznowienie gry. M6 wymaga prób kandydata z graczami na zatwierdzonym sprzęcie. M7 obejmuje wydanie i utrzymanie. [Założenia oraz zależności wcześniejszego planu M0–M7](stan-wody-plan.md) · [Scenariusz w kolejce produkcyjnej, #40](https://github.com/Hagrid862/GrandTheftAgent/issues/40)
