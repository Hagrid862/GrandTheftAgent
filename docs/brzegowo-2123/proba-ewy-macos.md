# Pierwsza sesja Ewy

Ta próba odpowiada na dwa pytania z [#24](https://github.com/Hagrid862/GrandTheftAgent/issues/24). Czy osoba, która pierwszy raz widzi oba brzegi, znajdzie dzieci poza wskazanym przystankiem? Czy po odejściu od celu wróci do ćwiczenia i rozpozna skutek własnej decyzji?

## Przygotowanie hosta. Usuń tę sekcję przed przekazaniem instrukcji uczestnikowi

Te polecenia uruchamiają zwykły pakiet Shipping bez trybu QA. Przed sesją sprawdź, czy repozytorium zawiera `Builds/Waterline.app`. W Terminalu przejdź do katalogu repozytorium i utwórz nowy profil dla każdej osoby. Użyj numeru sesji zamiast nazwiska. Przykład poniżej zakłada pierwszą sesję 4 grudnia 2026 roku.

```zsh
set -e
APP="$PWD/Builds/Waterline.app"
PROFILE="$HOME/Library/Containers/com.YourCompany.GrandTheftAgent/Data/Library/Caches/EwaPlaytest-20261204-P01"
mkdir "$PROFILE"
cat > "$PROFILE/GameUserSettings.ini" <<'INI'
[/Script/Engine.GameUserSettings]
ResolutionSizeX=1280
ResolutionSizeY=800
INI
open -n "$APP" --args -windowed -ResX=1280 -ResY=800 \
  "-UserDir=$PROFILE" \
  "-GameUserSettingsINI=$PROFILE/GameUserSettings.ini" \
  -language=en
```

`-UserDir` kieruje zapis gry do `"$PROFILE/Saved"`. Zapis Ewy trafia więc do `"$PROFILE/Saved/SaveGames/Ewa.sav"`, a ustawienia obrazu do osobnego pliku profilu. Katalog profilu leży w kontenerze aplikacji `com.YourCompany.GrandTheftAgent`, który macOS już utworzył dla tej gry. Nie zmieniaj domyślnego konta macOS ani ustawień globalnych. Nie otwieraj dwóch procesów gry na tym samym profilu naraz.

Zachowaj w tym samym oknie Terminala wartości `APP` i `PROFILE`. Po zakończeniu sesji zamknij grę. Żeby ponownie otworzyć zapis tej osoby i sprawdzić pokwitowanie, uruchom ponownie poniższe polecenie z tym samym `PROFILE`:

```zsh
open -n "$APP" --args -windowed -ResX=1280 -ResY=800 \
  "-UserDir=$PROFILE" \
  "-GameUserSettingsINI=$PROFILE/GameUserSettings.ini" \
  -language=en
```

Dla kolejnej osoby ustaw nową końcówkę, na przykład `P02`, i nie kopiuj poprzedniego katalogu profilu. Po przygotowaniu hosta usuń tę sekcję z kopii instrukcji, którą zobaczy uczestnik.

## Przygotowanie

Zaproś trzy osoby, które dotąd nie grały w odcinek Ewy i nie widziały trasy. Wśród nich powinna być przynajmniej jedna osoba rzadko grająca na klawiaturze. Każda zaczyna od sceny otwarcia na osobnym, pustym profilu. Zanotuj rewizję pakietu, język, rozdzielczość i urządzenie. Na referencyjnym Macu użyj klawiatury, myszy i okna 1280 × 800. Do obserwacji wystarczy numer sesji. Zachowaj osobisty zapis osoby korzystającej na co dzień z komputera.

## Przebieg

Powiedz: "Zagraj do chwili, w której uznasz, że ćwiczenie Ewy się skończyło. Możesz po drodze robić inne rzeczy." Po angielsku: "Play until you think Ewa's drill is over. You can do other things along the way." Daj uczestnikowi do 15 minut. Zegar rusza przy pierwszym ruchu. Jeśli poprosi o pomoc, zanotuj pytanie, miejsce i udzieloną wskazówkę. Zakończenie po podpowiedzi nadal dostarcza obserwacji miejsca utknięcia.

Zapisz, co gracz zrobił przy Mai, gdzie pierwszy raz sam wybrał drogę i po czym rozpoznał miejsce oczekiwania dzieci. Jeśli odszedł od celu, zanotuj miejsce, powód powrotu widoczny na ekranie i to, dokąd trafił. Po zmianie przystanku zostaw mu minutę na własne działanie. Dopiero wtedy zapytaj: "Gdzie zatrzyma się następny autobus? Skąd to wiesz? Co chciałeś jeszcze sprawdzić?". Kiedy uczestnik dobrowolnie kończy wcześniej, zapisz to i podany przez niego powód.

| Sesja | Build, język i doświadczenie | Obserwacja przy Mai i pierwszy samodzielny skręt | Zejście z trasy, powrót lub pomoc | Czas ukończenia i następne działanie | Słowa uczestnika po grze |
| --- | --- | --- | --- | --- | --- |
| 1 | | | | | |
| 2 | | | | | |
| 3 | | | | | |

Do utrzymania dwóch dzielnic potrzeba dwóch osób z trzech, które samodzielnie odnajdą dzieci, wrócą do kopii i wskażą skutek zmiany przystanku. Ocenę swobodnego zwiedzania zapisz osobno. Jeśli nikt dobrowolnie nie zboczył z trasy, wynik tej części pozostaje otwarty. W następnej grupie, po pierwszej samodzielnej wizycie na drugim brzegu, poproś o obejrzenie wybranego miejsca i powrót do sprawy autobusu. Oznacz ten powrót jako wywołany poleceniem. Jeśli dwie osoby stracą orientację w tym samym punkcie, popraw wskazówkę właśnie tam i powtórz próbę z nową trójką przed powiększeniem obszaru. Sesję przerwaną awarią stanowiska można powtórzyć z tą samą osobą tylko przed poznaniem trasy.

## Pakiet i kontrola automatyczna

Zbuduj i uruchom automatyczną próbę pakietu poleceniem:

    python3 Tools/build.py --ewa-test

Skrypt uruchamia osiem prób. Cztery podstawowe łączą angielski lub polski z wyborem ciszy lub mikrofonu. Pozostałe przesuwają kotwice, podmieniają znak, usuwają go lub sprawdzają ponowne użycie jego tagu `EwaBoard`. Każda próba zaczyna się na mapie portu, gdzie skrypt naciska Q. Po zapisie zamyka grę. Drugi proces wczytuje aktywny cel na tym samym profilu i prowadzi Ewę do nowego przystanku. Trzeci otwiera ukończone ćwiczenie i sprawdza decyzję Mai, tablicę i autobus. Identyfikatory ośmiu profili są w `result.json`, a logi w `Artifacts/<przebieg>/ewa/<język>/<wybór>/`. W tabeli powyżej wpisz obserwacje osób grających samodzielnie.
