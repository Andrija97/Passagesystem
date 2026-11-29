# Passagesystem i C

Administrationsprogram för ett mindre passagesystem. Programmet körs i terminalen och simulerar kortläsare, dörr och statuslampa. Det behövs ingen fysisk kortläsare eller Arduino.

> **Status:** Under utveckling. Kortskanning saknas än. Se [kända fel](#kända-fel).

## Funktioner

- [x] Öppna dörren på distans (grön lampa i 3 sekunder, sedan släckt)
- [x] Lista samtliga kort (kortnummer, behörighet, datum)
- [x] Lägga till nytt kort (4–16 siffror, inga dubbletter, välj behörighet direkt)
- [x] Ändra behörighet för ett kort (ge/återkalla utan att ta bort kortet)
- [ ] Simulera kortskanning (grön/röd lampa)
- [x] Avsluta programmet kontrollerat (minnet frigörs)

## Krav för att bygga

- En C-kompilator med stöd för C11 (t.ex. GCC/MinGW, Clang eller MSVC)
- CMake 3.16 eller senare

## Bygga

Från projektets rotkatalog:

```bash
cmake -S . -B build
cmake --build build
```

På Windows med MinGW kan generatorn behöva anges:

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

I CLion räcker det att öppna mappen och trycka **Build**.

## Köra

```bash
./build/passagesystem          # Linux/macOS
.\build\passagesystem.exe      # Windows
```

## Struktur

```
.
├── CMakeLists.txt
├── include/
│   ├── card.h        # struct Card (kortnummer, behörighet, datum)
│   ├── card_list.h   # struct CardList – dynamisk array
│   ├── door.h        # struct Door + enum LampState
│   └── input.h       # Säker inmatning
├── src/
│   ├── main.c        # struct AccessSystem, meny och menyval
│   ├── card_list.c   # malloc/realloc/free, sökning, validering
│   ├── door.c        # Simulerad dörr/lampa, plattformsoberoende sleep
│   └── input.c       # read_line, read_int, read_yes_no
└── docs/
    └── dagbok.md     # Utvecklingsdagbok
```

### Datamodell

| Fält         | Typ        | Beskrivning                                   |
|--------------|------------|-----------------------------------------------|
| `number`     | `char[17]` | Kortnummer som text (bevarar inledande nollor) |
| `has_access` | `bool`     | Om kortet har behörighet                      |
| `added_date` | `char[11]` | Datum då kortet lades till, `ÅÅÅÅ-MM-DD`      |

`CardList` börjar med plats för 4 kort (`malloc`) och dubblar kapaciteten med `realloc` när den blir full. Allt minne frigörs med `free` när programmet avslutas.

Systemets hela tillstånd ligger i `AccessSystem { CardList cards; Door door; }`, som skapas lokalt i `main`. Inga globala variabler används.

### Inmatning

All inmatning läses som hela rader med `fgets` och en begränsad buffert, aldrig med `scanf`. Tal tolkas med `strtol`. Ett tal godkänns bara om hela raden är ett tal inom tillåtet intervall.

**Regler för kortnummer:** 4–16 tecken, endast siffror (`0`–`9`). Inledande nollor är tillåtna och bevaras. Samma kortnummer kan bara registreras en gång.

## Kända fel

| ID | Beskrivning | Status |
|----|-------------|--------|
| F1 | Om man skriver en bokstav i menyn hamnar programmet i en oändlig loop | Åtgärdad dag 3 |
| F2 | Å, ä och ö visas som skräptecken i PowerShell/cmd | Åtgärdad dag 3 |
| F3 | Samma kortnummer kunde registreras flera gånger | Åtgärdad dag 4 |
| F4 | Grön lampa visas inte förrän efter 3 s när programmet körs i CLion | Öppen |
