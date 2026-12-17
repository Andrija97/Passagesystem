# Passagesystem i C

Administrationsprogram för ett mindre passagesystem. Programmet körs i terminalen och simulerar kortläsare, dörr och statuslampa. Det behövs ingen fysisk kortläsare eller Arduino.

> **Status:** Alla funktionella krav är implementerade. Kortregistret sparas i fil, och felaktigt filinnehåll hanteras kontrollerat. 123 automatiska kontroller går igenom. Teknisk rapport finns som utkast.

## Funktioner

- [x] Öppna dörren på distans (grön lampa i 3 sekunder, sedan släckt)
- [x] Lista samtliga kort (kortnummer, behörighet, datum)
- [x] Lägga till nytt kort (4–16 siffror, inga dubbletter, välj behörighet direkt)
- [x] Ändra behörighet för ett kort (ge/återkalla utan att ta bort kortet)
- [x] Simulera kortskanning (grön = behörig, röd = ej behörig, röd + meddelande = okänt kort)
- [x] Avsluta programmet kontrollerat (minnet frigörs)
- [x] Kortregistret sparas i fil och läses in vid nästa start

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

Programmet byggs med `-Wall -Wextra -Wpedantic` (GCC/Clang) eller `/W4` (MSVC) och ska inte ge några varningar. Om varningar ska behandlas som fel:

```bash
cmake -S . -B build -DPASSAGE_WERROR=ON
cmake --build build
```

## Köra

```bash
./build/passagesystem                # Linux/macOS, använder cards.txt
.\build\passagesystem.exe            # Windows, använder cards.txt
.\build\passagesystem.exe min.txt    # valfri fil för kortregistret
```

### Var sparas korten?

Kortregistret sparas i `cards.txt` i programmets **arbetskatalog**, alltså den katalog som programmet startas från, inte den katalog där `.exe`-filen ligger. Vid start skrivs det ut vilken fil som används:

```text
Kortregister: cards.txt (2 kort inlästa)
```

> **CLion:** Som standard körs programmet i `cmake-build-debug/`. Ange en egen fil eller arbetskatalog under *Run → Edit Configurations → Program arguments / Working directory* om samma register ska användas från både CLion och terminalen.

Registret sparas direkt efter varje ändring. `cards.txt` finns i `.gitignore` och checkas inte in.

## Testa

Automatiska tester byggs tillsammans med programmet och körs med CTest:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Testerna kan också köras direkt med `build/passage_tests`. Utskriften visar antal kontroller och fel per testsvit, och programmet returnerar 0 om allt gick igenom.

| Testsvit | Vad som testas |
|----------|----------------|
| `card_list` | Validering av kortnummer (gränserna 3/4/16/17 tecken), tillväxt med `realloc`, sökning, felfallet när listan inte kan växa, heltalsöverspill |
| `access` | Beslut vid kortskanning (grön/röd/okänt), ändrad behörighet, dörren låst och lampan släckt efter signal |
| `door` | Signaltid 3 s, lampa släckt och dörr låst efter signal |
| `storage` | Spara och läsa tillbaka, felaktiga rader, dubbletter, CRLF, BOM, fil utan giltiga rader, säkerhetskopia |
| `input` | Kortnummer på 4/16/17 tecken, för långa rader, felaktiga menyval, j/n-frågor, EOF |

Se [docs/dagbok.md](docs/dagbok.md) för manuella tester och de fel (F1–F14) som hittats och åtgärdats under arbetet.

## Struktur

```
.
├── CMakeLists.txt
├── include/
│   ├── access.h      # struct AccessSystem, enum AccessDecision
│   ├── card.h        # struct Card (kortnummer, behörighet, datum)
│   ├── card_list.h   # struct CardList – dynamisk array
│   ├── door.h        # struct Door + enum LampState
│   ├── input.h       # Säker inmatning (enum InputResult)
│   ├── menu.h        # Huvudmeny (enum MenuChoice)
│   └── storage.h     # Spara/läsa kortregistret (enum StorageResult)
├── src/
│   ├── main.c        # Samordnar: start, inläsning, meny, städning
│   ├── access.c      # access_check (rent beslut), access_scan (beslut + lampa)
│   ├── menu.c        # menu_run och en handler per menyval
│   ├── card_list.c   # malloc/realloc/free, sökning, validering
│   ├── door.c        # door_signal: lampa + väntan, plattformsoberoende sleep
│   ├── input.c       # read_line, read_int, read_yes_no
│   └── storage.c     # storage_load (validering), storage_save (via .tmp), storage_backup
├── tests/
│   ├── test_util.h       # CHECK-makro och struct TestStats
│   ├── test_main.c       # Kör alla testsviter
│   ├── test_card_list.c
│   ├── test_storage.c
│   ├── test_input.c
│   ├── test_access.c
│   └── test_door.c
└── docs/
    ├── dagbok.md            # Utvecklingsdagbok (F1–F14)
    └── teknisk_rapport.md   # Teknisk rapport (uppgift 3)
```

### Datamodell

| Fält         | Typ        | Beskrivning                                   |
|--------------|------------|-----------------------------------------------|
| `number`     | `char[17]` | Kortnummer som text (bevarar inledande nollor) |
| `has_access` | `bool`     | Om kortet har behörighet                      |
| `added_date` | `char[11]` | Datum då kortet lades till, `ÅÅÅÅ-MM-DD`      |

`CardList` börjar med plats för 4 kort (`malloc`) och dubblar kapaciteten med `realloc` när den blir full. Allt minne frigörs med `free` när programmet avslutas.

Systemets hela tillstånd ligger i `AccessSystem { CardList cards; Door door; const char *data_path; }` (`access.h`), som skapas lokalt i `main` och skickas som pekare till de funktioner som behöver det. Inga globala variabler används.

### Filformat

Textfil med ett kort per rad: `kortnummer;behörighet;datum`, där behörighet är `1` (ja) eller `0` (nej).

```text
0042;1;2026-11-10
1111;0;2026-11-10
```

**Felhantering vid inläsning:**

| Situation | Beteende |
|-----------|----------|
| Filen finns inte | Normalt vid första start. En ny fil skapas när första kortet läggs till. |
| Felaktig rad (fel antal fält, ogiltigt kortnummer, behörighet ≠ 0/1, ogiltigt datum, för lång rad) | Raden hoppas över med en varning som anger radnummer och orsak. Originalfilen kopieras till `<fil>.bak`. |
| Dubblett av kortnummer | Den första förekomsten behålls, och dubbletten hoppas över med en varning. |
| Filen har innehåll men inga giltiga rader | Programmet avslutas utan att röra filen (troligen fel fil). |
| Filen kan inte öppnas (t.ex. sökvägen är en katalog) | Felmeddelande, och programmet avslutas. |

Tomma rader, Windows-radslut (CRLF) och UTF-8 BOM är tillåtna.

**Säker sparning:** Registret skrivs först till `<fil>.tmp` och ersätter sedan den riktiga filen i ett steg. Om skrivningen misslyckas ligger den gamla filen kvar.

### Inmatning

All inmatning läses som hela rader med `fgets` och en begränsad buffert, aldrig med `scanf`. Tal tolkas med `strtol`. Ett tal godkänns bara om hela raden är ett tal inom tillåtet intervall.

- **För lång rad:** resten av raden kastas, så den kan inte läcka in i nästa fråga. Användaren får ett felmeddelande.
- **EOF (Ctrl+Z / Ctrl+D eller slut på indata från fil/pipe):** programmet avslutas kontrollerat och frigör minnet. Det går därför att köra programmet med förberedd indata, t.ex. `passagesystem.exe < indata.txt`.

**Regler för kortnummer:** 4–16 tecken, endast siffror (`0`–`9`). Inledande nollor är tillåtna och bevaras. Samma kortnummer kan bara registreras en gång.

## Exempel på körning

```text
Kortregister: cards.txt (2 kort inlästa)

===== PASSAGESYSTEM =====
1. Öppna dörren på distans
2. Lista alla kort
3. Lägg till kort
4. Ändra behörighet
5. Simulera kortskanning
6. Avsluta
Val: 5
Dra kortet (ange kortnummer): 0042
[LAMPA: GRÖN] Åtkomst beviljad - dörren är upplåst.
[LAMPA: SLÄCKT]
```

## Kända fel

| ID | Beskrivning | Status |
|----|-------------|--------|
| F1 | Om man skriver en bokstav i menyn hamnar programmet i en oändlig loop | Åtgärdad dag 3 |
| F2 | Å, ä och ö visas som skräptecken i PowerShell/cmd | Åtgärdad dag 3 |
| F3 | Samma kortnummer kunde registreras flera gånger | Åtgärdad dag 4 |
| F4 | Grön lampa visas inte förrän efter 3 s när programmet körs i CLion | Åtgärdad dag 7 |
| F5 | Kompilatorvarning: jämförelse mellan `int` och `size_t` | Åtgärdad dag 8 |
| F6 | Minnesläcka och felaktig kapacitet om `realloc` misslyckas | Åtgärdad dag 8 |
| F7 | För långa kortnummer klipptes, och resten lästes som svar på nästa fråga | Åtgärdad dag 9 |
| F8 | Oändlig loop när stdin tar slut (EOF, Ctrl+Z eller indata från pipe) | Åtgärdad dag 9 |
| F9 | Kortregistret "försvann" mellan CLion och terminalen (olika arbetskatalog) | Åtgärdad dag 10 |
| F10 | Felaktiga rader i datafilen (ogiltigt kortnummer, dubbletter) lästes in utan varning | Åtgärdad dag 11 |
| F11 | Andra sparningen misslyckades på Windows (`rename` ersätter inte befintlig fil) | Åtgärdad dag 11 |
| F12 | Första raden avvisades om filen var sparad med UTF-8 BOM (Notepad/PowerShell) | Åtgärdad dag 11 |
| F13 | Kortnummer med exakt 16 siffror avvisades som för långt (hittat av automatiskt test) | Åtgärdad dag 12 |
| F14 | Heltalsöverspill i storleksberäkningen för `realloc` (hittat vid kodgranskning) | Åtgärdad dag 13 |
