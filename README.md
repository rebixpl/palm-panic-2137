# Palm Panic 2137 · Ostatni kurs

W białej Corolli Janka ktoś zostawił słońce. Odwieź je przez port, lotnisko i Neonową Milę. Masz pięciu rywali, dwa okrążenia i radio, które wie o twojej jeździe trochę za dużo.

![Nocny wyścig na Neonowej Mili. Taksówka Janka goni stawkę na mokrym asfalcie w świetle neonów.](docs/neony.jpg)

**[Pobierz grę](#pobierz-grę)** · [Galeria](#z-garażu-w-miasto) · [Sterowanie](#pierwszy-kurs) · [Budowanie ze źródeł](palm2137/README.md#projekt)

## Pobierz grę

| System | Paczka ZIP | Po rozpakowaniu |
| --- | --- | --- |
| Windows 10 lub 11 · x64 · DirectX 11 | [Pobierz na Windows](https://github.com/rebixpl/palm-panic-2137/releases/latest/download/Palm-Panic-2137-Windows-x64.zip) | Uruchom `PalmPanic2137.exe`. Pełny ekran włączysz przez **F11** lub **Alt + Enter**. |
| macOS 14+ · Apple Silicon | [Pobierz na Maca](https://github.com/rebixpl/palm-panic-2137/releases/latest/download/Palm-Panic-2137-macOS-arm64.zip) | Przenieś `Palm Panic 2137.app` do Aplikacji. Pełny ekran włączysz przez **⌘ + Enter**. |

Rozpakuj całe archiwum. Gra działa offline. Przy pierwszym uruchomieniu system może wyświetlić ostrzeżenie. Wersja Windows nie ma podpisu wydawcy, a aplikacja na Maca ma podpis lokalny bez notaryzacji Apple.

> Wszystkie ujęcia pochodzą z wersji macOS (Metal). [Wydanie 1.2.0 i nagrania w 720p](https://github.com/rebixpl/palm-panic-2137/releases/tag/v1.2.0)

## Z garażu w miasto

Wybierz Volvo V70, taksówkę Janka, Chili GT albo Hot Dog Busa. W Porcie Laguna wystarczy podium. Na lotnisku musisz być w pierwszej dwójce. Na Neonowej Mili liczy się już tylko zwycięstwo.

| Port Laguna · start o zachodzie słońca | Chili GT · noc za kierownicą |
| :--- | :--- |
| [![Start nad zatoką przy diabelskim młynie](docs/port.jpg)](docs/port.jpg) | [![Zegary Chili GT i widok na nocne miasto z kabiny](docs/kabina.jpg)](docs/kabina.jpg) |
| **George Droid · ucieczka z łupem** | **Kurs bez paragonu · slalom między bojami** |
| [![Volvo ucieka przed mechem na Neonowej Mili](docs/droid.jpg)](docs/droid.jpg) | [![Volvo na pływakach mija żaglówki w zatoce](docs/amfibia.jpg)](docs/amfibia.jpg) |
| **Na piechotę · pod światłami klubu** | **Lot 2137 · nad dachami Vice City** |
| [![Parkiet i oświetlona scena pod palmami](docs/klub.jpg)](docs/klub.jpg) | [![Samolot pasażerski zbliża się do bramki nad miastem](docs/lot.jpg)](docs/lot.jpg) |

### Lot 2137 · dwie kamery

Najpierw widać całe miasto za skrzydłami. Po zmianie kamery śledź kolejny pierścień przez przednią szybę. W grze przełączasz widok klawiszem **C**.

[![Lot nad Vice City z kamery za samolotem i z kokpitu](docs/lot-2137.gif)](https://github.com/rebixpl/palm-panic-2137/releases/download/v1.2.0/lot-2137.mp4)

[Obejrzyj lot w 720p · MP4](https://github.com/rebixpl/palm-panic-2137/releases/download/v1.2.0/lot-2137.mp4)

## Pierwszy kurs

W garażu wybierz auto klawiszami **A / D**. Naciśnij **Enter**, żeby otworzyć odprawę, i jeszcze raz **Enter**, żeby ruszyć. Wolisz od razu nocny wyścig? Wciśnij **Tab**, wybierz szybki wyścig i otwórz mapy klawiszem **G**. Szukaj **Neonowej Mili**.

[![Przejazd pod neonowymi bramami i odbicia na mokrej jezdni](docs/neonowa-mila.gif)](https://github.com/rebixpl/palm-panic-2137/releases/download/v1.2.0/neonowa-mila.mp4)

[Obejrzyj przejazd w 720p · MP4](https://github.com/rebixpl/palm-panic-2137/releases/download/v1.2.0/neonowa-mila.mp4)

| Klawisze | Działanie |
| --- | --- |
| **W / S** · **A / D** | Gaz i hamulec · skręt |
| **Spacja** · **E** | Drift · użycie bonusu |
| **C** · przytrzymaj **B** | Zmiana kamery · spojrzenie w tył |
| **H** · **T** | Gęsi klakson · radio Fala 21:37 |
| **K** · **G** · **O** | Dziennik misji · mapy · ustawienia |
| **P** · **Esc** | Pauza · powrót |

**Masz ochotę na pościg?** W garażu otwórz **K**, wybierz **George Droid** i zatwierdź Enterem. Na moście omijaj czerwony pas. Osłonę pod **E** masz tylko raz.

[Pełna instrukcja i opis misji](palm2137/README.md) · [Kod gry w C++20](palm2137/) · [Pierwsza wersja w asemblerze ARM64](docs/arm64.md)
