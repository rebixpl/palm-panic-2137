# Palm Panic 2137 · Ostatni kurs

W białej Corolli Janka ktoś zostawił słońce. Odwieź je przez port, lotnisko i nocne miasto. Kacper oferuje nitro, a Iga potrafi załatwić osiem sekund immunitetu. Tylko nie pytaj, kto zapłaci za postój.

## Uruchomienie

Otwórz **Palm Panic 2137.app**. Aplikacja zawiera modele i nagrania. Po zbudowaniu działa offline. W garażu Enter otwiera pierwszy akt, a kolejny Enter rozpoczyna odliczanie. Tryb szybkiego wyścigu udostępnia od razu wszystkie trzy trasy.

| Klawisze | Działanie |
| --- | --- |
| ⌘ Enter lub zielony przycisk okna | Przełącz pełny ekran |
| A / D lub strzałki w bok | Wybierz auto lub skręć |
| J / L | Obróć auto w garażu |
| C / R w garażu | Zmień lakier lub kolor felg |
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

Każdy wyścig ma dwa okrążenia i pięciu komputerowych przeciwników. W porcie wystarczy podium, na lotnisku liczą się pierwsze dwa miejsca, na Neonowej Mili wygrywa tylko pierwszy. Gra zapisuje lokalnie następny akt, czasy i ustawienia auta. Po finale można ponownie rozegrać historię. Przy wyborze auta zmieniony lakier pozostaje aktywny. Pierwsza próbka przywraca fabryczny kolor.

## Modele

Auta mają stylizowane proporcje. Dla białej taksówki punktem odniesienia były [Corolla z Warszawy](https://www.olx.pl/d/oferta/wynajem-nowa-toyota-corolla-kierowca-uber-bolt-airport-lpg-CID3018-ID19LTAS.html) i [zdjęcie oznaczeń na drzwiach](https://www.olx.pl/d/oferta/toyota-corolla-od-250-zl-tydzien-do-pracy-taxi-bolt-beter-warszawa-CID3018-ID19JHwv.html). Tył kombi i linię szyb porównałem ze zdjęciami [Volvo V70 z 2009 roku](https://www.swanmotorcompany.co.uk/vehicle-details/used-volvo-v70-se-for-sale-in-bristol-u555562/). Inspiracją dla fikcyjnych Chili GT i Hot Dog Busa były [sportowe coupé z otwartymi reflektorami](https://www.importavehicle.com/vehicles/440/1990-toyota-mr2) i [mobilny bar](https://www.willowcatering.co.uk/classic). Gra nie zawiera zdjęć z ogłoszeń.

## Projekt

Kod rozgrywki, tras i interfejsu korzysta z C++20. Warstwa Objective-C++ obsługuje Cocoa, AVFoundation, CoreText i Metal. Metal kompiluje shadery w trakcie uruchamiania. Symulacja działa w stałym kroku 120 Hz z asystą prowadzenia wzdłuż drogi. To zręcznościowe wyścigi na zamkniętych torach. Dialogi są nagrane wcześniej i reagują na zdarzenia w grze.

Z tego folderu na Macu Apple Silicon z Xcode możesz wykonać poniższe polecenia.

- `make run` buduje aplikację i ją otwiera. Korzysta z modeli w assets, nowych nagrań ElevenLabs w voices oraz dźwięków pierwszej części w ../audio.
- `make check` uruchamia testy rozgrywki i renderowania Metal. Zrzuty gry zapisują się w build. Test używa osobnego stanu i nie zmienia postępów użytkownika.
- `make inspect` uruchamia Blendera, renderuje zestaw 12 ujęć oraz zbliżenie kierowcy w build.
- `make models` generuje z art/garage.py nową scenę art/PalmGarage.blend i pliki siatek. Nadpisuje scenę, więc przed ponownym generowaniem zachowaj osobną kopię ręcznych zmian w Blenderze.

Wersja w asemblerze nadal ma własną aplikację i Makefile w katalogu nadrzędnym.
