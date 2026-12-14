# Palm Panic 2137 · Ostatni kurs

W białej Corolli Janka ktoś zostawił słońce. Odwieź je przez port, lotnisko i nocne miasto. Kacper oferuje nitro, a Iga potrafi załatwić osiem sekund immunitetu. Tylko nie pytaj, kto zapłaci za postój.

[← Pobieranie i galeria](../README.md) · [Sterowanie](#wydane-paczki) · [Budowanie](#projekt)

## Lokalna wersja na macOS

Uruchom przez `make run` w katalogu `palm2137`. Poniższe zmiany są w lokalnym wydaniu na Maca. Wcześniejsze paczki na GitHubie ich nie zawierają.

- Podczas jazdy **C** przełącza widok z kabiny i zza samochodu. Przytrzymaj **B**, żeby spojrzeć do tyłu. W garażu **C** zmienia lakier.
- Każde auto ma własną deskę, ruchome zegary i kierownicę. Lusterko pokazuje ruch za samochodem.
- Przy dużej prędkości krótkie naciśnięcie daje łagodniejszy skręt. Wjazd na rampę po łuku i wybicie zależą od toru jazdy oraz prędkości.
- Dźwięki silnika, powietrza i zawieszenia powstają na żywo. Rozpędź Chili GT i puść gaz na wysokich obrotach, żeby usłyszeć serię strzałów. Z zewnątrz widać też płomień i iskry.
- `make scenery` odtwarza modele otoczenia i kabin w Blenderze oraz zapisuje `art/PalmCity.blend`. Potem `make inspect-scenery` renderuje podgląd do `build/city-check.png`. Do samej jazdy Blender jest zbędny.

### Kurs bez paragonu

W garażu wciśnij **K**, przejdź do **06** i potwierdź Enterem. Drugim Enterem otworzysz odprawę. Wybrane auto dostanie pływaki. Płyń z mariny między świecącymi bojami, używając W, A, S i D. Za trzy bramki otrzymasz nitro pod **E** na starcie wyścigu na Little Saint James. Wygraj jedno okrążenie z pięcioma rywalami. Po porażce ponawiasz sam wyścig.

Misja jest fikcyjną satyrą. Obrys brzegu w skali metrycznej i położenie budynków pochodzą z [OpenStreetMap](https://www.openstreetmap.org/way/157804855). Dane © OpenStreetMap contributors, [ODbL 1.0](https://www.openstreetmap.org/copyright). Przetworzony wyciąg w `art/shore.json` jest dostępny na tej samej licencji. Wysokości terenu, fasady, tor i odległość od miasta są autorskie. Polecenie `make island` odtwarza `art/Island.blend` oraz siatkę wyspy.

### Diddy Oil Party i Epstein Files

Po wygranej na wyspie Enter prowadzi na imprezę. Z garażu możesz też wejść od razu przez **K → 07** lub **K → 08**. To fikcyjna parodia. Postacie i miejsca występują w wymyślonych sytuacjach. Dialogi nagrano głosami bibliotecznymi ElevenLabs.

- **07** obejmuje dwa zadania. Na trzech oznaczonych parkietach przytrzymaj **E**, potem podejdź do Jeffreya i zaprowadź go do różowej bramy. Żółty wykrzyknik oznacza, że agent cię zauważył. Czerwony sygnalizuje pościg. Na łatwym i normalnym poziomie podczas eskorty ściga cię jeden agent naraz. Na trudnym mogą też złapać Jeffreya. Po złapaniu wznawiacie eskortę razem od ostatniego punktu. Użyj **E** blisko agenta, żeby się poślizgnął. Pasek pod podpowiedzią pokazuje, kiedy znów możesz użyć olejku. Poruszaj się przez **WASD** lub strzałki, przytrzymaj **spację**, żeby biec. Enter pomija wstęp.
- **08** zaczyna się w podziemnym archiwum. Podnieś trzy teczki klawiszem **E**, wejdź w bramę i płyń do Vice City. W porcie schowaj się na dwie sekundy za dowolną skrzynią na zielonym polu. Możesz stanąć po dowolnej z dwóch oznaczonych stron skrzyni. Zaczekaj, aż pasek się zapełni, a potem omiń czerwone kręgi i dotrzyj do białej taksówki. Jeśli patrol złapie cię po zaliczeniu ukrycia, wrócisz do swojej kryjówki.
- `make party` odtwarza w Blenderze scenę, postacie i rekwizyty. Skrypt `art/heads.py` buduje trzy głowy z profili anatomicznych i mapuje dostarczone zdjęcia przez UV. `make inspect-heads` zapisuje w `build/sculpts.png` widoki bez tekstur oraz z teksturami. W grze wykorzystano osiem kwestii, trzy efekty i instrumentalny utwór z ElevenLabs.

W misjach pieszych WASD działa względem kamery. Przeciągnij myszą z wciśniętym lewym lub prawym przyciskiem, przesuń dwoma palcami po gładziku albo obracaj widok klawiszami J i L. Spacja włącza bieg.

### 09 · Lot 2137

Z garażu wybierz **K → 09 → Enter → Enter** albo kontynuuj po misji 08. Ten fikcyjny rozdział ma 17 polskich kwestii z dubbingiem ElevenLabs i opcjonalnymi napisami. Enter pomija rozmowę pasażerów lub finał. Modele samolotu, kokpitu, kabiny i dwóch głównych postaci można odtworzyć przez `make astra`.

1. Podejdź do oznaczonego wejścia i naciśnij **E**. **Enter** pomija rozmowę pasażerów. Po rozbiegu steruj wysokością przez **W/S**, przesuwaj się na boki przez **A/D**. **C** przełącza widok między kokpitem a kamerą za samolotem. Przytrzymaj **B**, żeby spojrzeć na samolot z przodu. **Spacja** przyspiesza. Kieruj się w stronę rombu na ekranie. Gdy odchylenie od osi bramki spadnie poniżej 20 m, romb zmieni kolor ze złotego na miętowy. Przeleć przez cztery pierścienie. Po pudle powtarzasz tylko dany odcinek.

<details>
<summary>Pomoc po locie · zawiera spoilery</summary>

1. Podejdź do konsoli i naciśnij **E**. Odtwórz sekwencję klawiszami cyfr nad literami. Przejdź przez portal po prawej.
2. W Wadowicach zdejmij trzy pieczęcie klawiszem **E**, podejdź do tronu i przyjmij tiarę. W cukierni **E** sprzedaje partię, **spacja** dokupuje piec. Do wygranej potrzeba trzech pieców i 21 monet. Stan firmy dotyczy bieżącej rozgrywki.

</details>

## Wydane paczki

Pobierz [wydanie dla swojego systemu](https://github.com/rebixpl/palm-panic-2137/releases/latest) i rozpakuj cały ZIP. Na Windowsie otwórz **PalmPanic2137.exe**, a na Macu **Palm Panic 2137.app**. Zostaw pliki gry w tym samym folderze. Gra działa offline.

W garażu Enter otwiera pierwszy akt, a kolejny Enter rozpoczyna odliczanie. Tryb szybkiego wyścigu udostępnia od razu wszystkie trzy trasy.

| Klawisze | Działanie |
| --- | --- |
| Windows Alt + Enter lub F11, macOS ⌘ Enter | Przełącz pełny ekran |
| A / D lub strzałki w bok | Wybierz auto lub skręć |
| J / L | Obróć auto w garażu |
| C / R w garażu | Zmień lakier lub kolor felg |
| K / G / O | Dziennik misji, mapy lub ustawienia. W trakcie wyścigu zatrzymują grę |
| W S / A D / Enter | Nawiguj w menu, zmieniaj ustawienia i zatwierdzaj wybór |
| T | Przełącz Falę 21:37, samą muzykę lub wyłącz radio |
| B | Przytrzymaj, żeby spojrzeć do tyłu |
| Tab | Przełącz fabułę i szybki wyścig |
| W / S w garażu | Wybierz trasę szybkiego wyścigu |
| W / S lub strzałki góra i dół | Gaz i hamulec |
| Spacja na zakręcie | Przytrzymaj drift przez minimum 0,42 s i puść, aby dostać turbo. Wymaga ponad 68 km/h. |
| E | Użyj premii ze skrzynki |
| H | Gęsi klakson spowalnia pobliskich rywali. Odnawia się po 4 sekundach. |
| 1 / 2 | Gdy zadzwoni centrala w kampanii, wybierz nitro Kacpra lub ochronę Igi |
| P / Esc | Pauza. Drugi Esc wraca do garażu |
| R w wyścigu | Rozpocznij wyścig ponownie |
| M / F / V | Dźwięk, licznik FPS z czasem klatki, VSync |
| Q | Zamknij grę |

**O → Oszczędzanie energii (30 FPS)** ogranicza liczbę renderowanych klatek w menu i podczas gry. Opcja jest domyślnie wyłączona. Gra zapamiętuje ją osobno od VSync. Klawisz **V** przełącza synchronizację pionową. Przy wyłączonym VSync i ECO gra nie narzuca limitu FPS, ale sterownik lub system może nadal ograniczać liczbę klatek.

Zwykły wyścig ma dwa okrążenia i pięciu komputerowych przeciwników. W porcie wystarczy podium, na lotnisku liczą się pierwsze dwa miejsca, na Neonowej Mili wygrywa tylko pierwszy. Gra zapisuje lokalnie następny akt, czasy i ustawienia auta. Po finale można ponownie rozegrać historię. Przy wyborze auta zmieniony lakier pozostaje aktywny. Pierwsza próbka przywraca fabryczny kolor.

## Zlecenia w dzienniku

W garażu naciśnij K. Wybierz misję klawiszami W i S, zatwierdź Enterem, wybierz auto i naciśnij Enter, żeby otworzyć odprawę. Menu działa też z myszą. W trakcie jazdy możesz sprawdzić dziennik bez utraty postępów. Zamknij go klawiszem Esc i wróć na trasę klawiszem P.

- **Papier na 21:37**. Muzeum otwiera wystawę fotograficzną. Zbierz trzy rolki przed 21:37, a potem dowieź je do mety. Na zebranie masz minutę od startu.
- **Próba podwozia**. Na lotnisku wyląduj po dwóch skokach z różowych ramp.
- **Trzy krótkie**. Na Neonowej Mili zatrąb klawiszem H w odległości do 30 metrów od trzech różnych żółtych przystanków.
- **George Droid**. Po napadzie na Bank Laguny wywieź łup na drugi koniec mostu. Mech ma trzy fazy pościgu. Zjedź z czerwonego pasa przed uderzeniem. Udany unik daje chwilowe przyspieszenie. Masz trzy punkty wytrzymałości i jedną ośmiosekundową osłonę pod E. Jeśli mech cię dogoni, pościg się kończy.

Pierwsze trzy zlecenia wymagają dojechania do mety po dwóch okrążeniach. Miejsce nie ma znaczenia. Ukończone zlecenia zapisują się niezależnie od kampanii.

## Prowadzenie i radio

Auto trzyma kierunek w przestrzeni. Na zakręcie trzeba skręcić. Puść gaz przed ciasnym łukiem, prowadź krótkimi naciśnięciami i wyprostuj tor jazdy przed rampą. W ustawieniach są trzy poziomy czułości i trzy poziomy rywali. Wyrównywanie tempa płynnie zmienia prędkość rywali w zależności od przewagi w metrach. Nie zmienia pozycji samochodów.

Na Fali 21:37 prezenter miesza wiadomości, ogłoszenia i absurdalne reklamy z muzyką. Dziesięć wejść jest losowanych bez powtórzeń do wyczerpania puli. Dialogi ekipy są niezależne od radia. W pościgu pierwszeństwo ma komunikacja z ekipą.

## Modele

Auta mają stylizowane proporcje. Dla białej taksówki punktem odniesienia były [Corolla z Warszawy](https://www.olx.pl/d/oferta/wynajem-nowa-toyota-corolla-kierowca-uber-bolt-airport-lpg-CID3018-ID19LTAS.html) i [zdjęcie oznaczeń na drzwiach](https://www.olx.pl/d/oferta/toyota-corolla-od-250-zl-tydzien-do-pracy-taxi-bolt-beter-warszawa-CID3018-ID19JHwv.html). Tył kombi i linię szyb porównałem ze zdjęciami [Volvo V70 z 2009 roku](https://www.swanmotorcompany.co.uk/vehicle-details/used-volvo-v70-se-for-sale-in-bristol-u555562/). Inspiracją dla fikcyjnych Chili GT i Hot Dog Busa były [sportowe coupé z otwartymi reflektorami](https://www.importavehicle.com/vehicles/440/1990-toyota-mr2) i [mobilny bar](https://www.willowcatering.co.uk/classic). Gra nie zawiera zdjęć z ogłoszeń.

## Projekt

Kod rozgrywki, tras i interfejsu korzysta z C++20. Warstwa Objective-C++ obsługuje Cocoa, AVFoundation, CoreText i Metal. Metal kompiluje shadery w trakcie uruchamiania. Symulacja działa w stałym kroku 120 Hz. Zderzenia uwzględniają orientację auta, masę, prędkość względną i wysokość nad asfaltem. To zręcznościowe wyścigi na zamkniętych torach. Dialogi są nagrane wcześniej i reagują na zdarzenia w grze.

### Windows x64

Gra korzysta z Win32, Direct3D 11, XAudio2 oraz [minimp3](https://github.com/lieff/minimp3) do dekodowania MP3. Ustawienia i postępy trafiają do `%LOCALAPPDATA%\Palm Panic 2137\profil.txt`.

Do kompilacji ze źródeł potrzebujesz Visual Studio 2022 z narzędziami C++, Windows SDK i Clang dla Windows. W Developer PowerShell dla x64 przejdź do katalogu `palm2137` i wykonaj `./windows/build.ps1`. Skrypt pobiera przypiętą wersję nagłówka minimp3, sprawdza jego SHA-256 i tworzy archiwum w `build/windows`. Opcja `PalmPanic2137.exe --test` sprawdza m.in. prezentację klatek, zapis profilu i symulację 16 wyścigów oraz zapisuje zrzuty z programowego renderera Direct3D WARP do podkatalogu `build`.

### macOS

Z tego folderu na Macu Apple Silicon z Xcode możesz wykonać poniższe polecenia.

- `make run` buduje aplikację i ją otwiera. Korzysta z modeli w assets, nowych nagrań ElevenLabs w voices oraz dźwięków pierwszej części w ../audio.
- `make check` uruchamia testy fizyki, misji, radia, 16 wyścigów i renderowania Metal. Zrzuty gry zapisują się w build. Test używa osobnego stanu i nie zmienia postępów użytkownika.
- `make inspect` uruchamia Blendera, renderuje zestaw 12 ujęć oraz zbliżenie kierowcy w build.
- `make models` generuje z art/garage.py nową scenę art/PalmGarage.blend i pliki siatek. Nadpisuje scenę, więc przed ponownym generowaniem zachowaj osobną kopię ręcznych zmian w Blenderze.

Wersja w asemblerze nadal ma własną aplikację i Makefile w katalogu nadrzędnym.

### Materiały i oświetlenie na Macu

Cztery atlasy z GPT Image w katalogu `assets` zawierają 16 próbek powierzchni. Przy starcie `src/materials.hpp` wylicza z jasności próbek przybliżoną wysokość, normalne, zacienienie zagłębień i chropowatość. Własny kolor obiektu nadaje odcień materiałowi. Szyby wykorzystują też odbicia, a woda, ogień, neony i lustra mają osobne shadery.

Piąty atlas zawiera cztery elewacje używane na wieżowcach. Metal dodaje cienie kontaktowe z bufora głębi i oświetlenie jezdni zależne od pozycji auta na nocnej trasie. Na mokrej nawierzchni nocnej trasy widać odbicia obiektów z bieżącego kadru. Przy krawędzi ekranu efekt stopniowo zanika.

Metal oblicza gęstość chmur w przestrzeni 3D, światło wewnątrz chmur oraz ich cień na ziemi. Woda korzysta z uproszczonego odbicia chmur. Po renderze sceny gra dodaje dwie skale poświaty, wyostrzenie, kompresję świateł i korekcję barw. Interfejs jest rysowany na końcu.
