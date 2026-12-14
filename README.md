# Palm Panic 2137 · Ostatni kurs

Wybierz Volvo V70, białą taksówkę Janka, Chili GT albo Hot Dog Busa. Ścigaj się w porcie, na lotnisku i między neonami. W radiu leci Fala 21:37, a po napadzie na Bank Laguny rusza za tobą George Droid.

## Pobierz i zagraj

| System | Pobierz ZIP | Po rozpakowaniu |
| --- | --- | --- |
| Windows 10 lub 11, x64, DirectX 11 | [Windows x64](https://github.com/rebixpl/palm-panic-2137/releases/latest/download/Palm-Panic-2137-Windows-x64.zip) | Otwórz folder gry i uruchom **PalmPanic2137.exe**. Pełny ekran włączysz przez **Alt + Enter** lub **F11**. |
| macOS 14 lub nowszy, Apple Silicon | [Mac z Apple Silicon](https://github.com/rebixpl/palm-panic-2137/releases/latest/download/Palm-Panic-2137-macOS-arm64.zip) | Otwórz **Palm Panic 2137.app**. Pełny ekran włączysz przez **Cmd + Enter**. |

Rozpakuj całe archiwum. Gra działa offline. Wydanie Windows nie ma podpisu wydawcy, a aplikacja na Maca ma podpis lokalny bez notaryzacji Apple. Przy pierwszym uruchomieniu system może wyświetlić ostrzeżenie.

**K** otwiera dziennik misji. Wybierz **George Droid**, zatwierdź Enterem i wystartuj z garażu. **W / S** to gaz i hamulec, **A / D** to skręt, **E** uruchamia osłonę w pościgu. [Sterowanie i opis misji](palm2137/README.md)

![Ucieczka Volvo przed George’em Droidem na Neonowej Mili](docs/poscig.png)

Najnowsza wersja w C++ dla Windows i macOS jest w [palm2137](palm2137/). Poniżej znajdziesz instrukcję pierwszej wersji w asemblerze ARM64, która została w głównym katalogu repozytorium.

---

# Palm Panic · ASS GAME

Burmistrz flaming odholował słońce. Wygraj trzy okrążenia w Zatoce Paragonu, zanim zamknie okienko.

## Uruchomienie

Otwórz **Palm Panic.app**. Aplikacja zawiera wszystkie dźwięki i działa offline na tym Macu z Apple Silicon. W garażu wybierz auto klawiszami A i D, potem naciśnij Enter.

| Klawisz | Działanie |
| --- | --- |
| W / S lub ↑ / ↓ | Gaz i hamowanie |
| A / D lub ← / → | Skręt |
| Spacja + skręt | Drift przy prędkości powyżej ok. 77 km/h. Puść po co najmniej 0,42 s, aby dostać turbo. |
| E | Użyj bonusu ze skrzynki |
| H | Gęsi klakson spowalnia pobliskich rywali przed autem. Odnawia się po 4 s. |
| P | Pauza i wznowienie |
| Esc | Pauza, następnie garaż. W garażu zamyka grę. |
| R / Q | Nowy wyścig / zamknięcie gry |
| M | Włącz lub wyłącz dźwięk |
| F / V | Ukryj licznik wydajności / przełącz VSync |

**Volvo V70 P3 (2009)** jest wszechstronne. Chili GT ma najwyższą prędkość maksymalną. Hot Dog Bus najlepiej przyspiesza i skręca. Wszystkie modele są stylizowane.

Na turkusowych strzałkach dostaniesz przyspieszenie albo wybijesz się z rampy. Skrzynka daje turbo, stado gęsi lub osiem sekund ochrony. Uważaj na pachołki i bandy. Warto mieć gotowy klakson na ostatnim okrążeniu.

## Budowanie i sprawdzanie

Po pobraniu źródeł na Maca z Apple Silicon i narzędziami programistycznymi Apple uruchom w katalogu projektu dowolne z poleceń poniżej.

- `make` buduje i podpisuje lokalnie aplikację.
- `make run` buduje i otwiera okno.
- `make check` uruchamia test w sesji graficznej macOS. Obejmuje trzy okrążenia, skrzynkę, drift, rampę, klakson, pauzę, ładowanie plików audio i kontrolę błędów OpenGL. Zapisuje surowe bufory RGBA 1280 × 720 w katalogu `build`. Na końcu mierzy renderowanie 180 klatek bez prezentacji na ekranie.

Licznik w oknie podaje średnią liczbę klatek na sekundę i średni czas klatki z ostatniego przedziału około 0,5 s. FREE oznacza wyłączony VSync. Wyświetlacz nadal ma własną częstotliwość odświeżania. Symulacja działa w stałym kroku 1/120 s.

## Konstrukcja

Kod gry jest napisany w asemblerze AArch64. Z poziomu asemblera wywołuje systemowe Cocoa, OpenGL/GLU, CoreText, CoreGraphics, QuartzCore i AVFoundation. Modele i geometria trasy powstają w kodzie. Muzyka i sześć efektów z ElevenLabs są dołączone w katalogu `audio`.

To wyścig jednoosobowy na jednym torze 3D z pięcioma rywalami. Sterowanie jest zręcznościowe. Silnik prowadzi auto wzdłuż osi trasy, a gracz kontroluje prędkość, tor jazdy w poprzek drogi, drift i bonusy. Prędkościomierz pokazuje wartość umowną. Okno ma stałe wymiary 1280 × 720 punktów z obsługą skali Retina.
