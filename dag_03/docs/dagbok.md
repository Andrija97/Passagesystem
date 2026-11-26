# Utvecklingsdagbok – Passagesystem

Dagboken beskriver vad som gjordes varje arbetsdag, vilka fel som hittades och hur de löstes. Felen numreras **F1, F2, ...** så att de kan refereras i den tekniska rapporten.

---

## Dag 1 – Projektstart och huvudmeny

**Mål:** Sätta upp projektet så att det går att bygga och köra en tom meny.

**Gjort:**
- Läste igenom kraven och delade upp arbetet i delmål (meny → datamodell → inmatning → funktioner → filhantering → test → dokumentation).
- Skapade `CMakeLists.txt` med C11 och `-Wall`.
- Skapade `.gitignore` så att `build/` och binärer inte hamnar i repot.
- Skrev `main.c` med en `while`-loop som visar menyn och tar emot ett val med `switch`.

**Designval:** Menyn körs i en `while`-loop med flaggan `running` i stället för att `main` anropar sig själv rekursivt. Det kräver uppgiften, och dessutom kan stacken aldrig växa hur långt som helst.

**Problem/fel:** Inga kända ännu. Jag har bara testat att mata in giltiga siffror.

**Nästa steg:** Datamodell för kort (`struct`) och en dynamisk array.

**Commits:**
- `chore: skapa projektstruktur med CMake och .gitignore`
- `feat: lägg till huvudmeny med while-loop`
- `docs: README med bygg- och körinstruktioner`

---

## Dag 2 – Datamodell och dynamisk array

**Mål:** Kunna lägga till och lista kort som lagras i en dynamiskt växande array.

**Gjort:**
- `include/card.h`: `struct Card` med kortnummer (text), behörighet (`bool`) och datum (text).
- `include/card_list.h` + `src/card_list.c`: `CardList` med `items`, `count` och `capacity`.
  - `card_list_init` allokerar plats för 4 kort med `malloc`.
  - `card_list_add` dubblar kapaciteten med `realloc` när arrayen är full.
  - `card_list_free` frigör minnet.
- Menyval 2 (lista) och 3 (lägg till) fungerar.
- Datum hämtas med `time()` + `localtime()` + `strftime("%Y-%m-%d")`.

**Designval:**
- Kortnumret lagras som `char[]` och inte som `int`. Annars skulle `0042` bli `42`, och långa kortnummer får inte plats i en `int`.
- Kapaciteten **dubblas** i stället för att öka med 1. Då behövs färre `realloc`-anrop (amorterat O(1) per insättning).

**Test (manuellt):**

| Indata | Förväntat | Faktiskt |
|--------|-----------|----------|
| `3`, `0042`, `2` | Kort 0042 listas med inledande nollor | OK |
| Lägg till 5 kort (fler än startkapaciteten 4) | Alla 5 listas | OK |
| `a` i menyn | Felmeddelande, menyn visas igen | **FEL – se F1** |
| Kör i PowerShell | Menyn visas med å, ä, ö | **FEL – se F2** |

### F1 – Oändlig loop vid bokstav i menyn
- **Reproduktion:** Starta programmet, skriv `a` och tryck Enter.
- **Observation:** Texten "Ogiltigt val, välj 1-6." och menyn skrivs ut om och om igen tills programmet stängs med Ctrl+C. Vid ett test där utdata skickades till en fil blev filen 88 MB på 3 sekunder.
- **Undersökning:** `scanf("%d", &choice)` misslyckas när nästa tecken inte är en siffra. Det tar då inte bort `a` från inmatningsbufferten, så nästa varv i loopen läser samma `a` igen. Eftersom returvärdet från `scanf` aldrig kontrolleras märker programmet inte att läsningen misslyckades.
- **Relaterat:** Om man anger ett kortnummer som är längre än 16 tecken klipper `scanf("%16s")` det tyst, och resten av raden tolkas som nästa menyval.
- **Status:** Öppen. Planen är att byta `scanf` mot `fgets` + `strtol` i en egen inmatningsmodul (dag 3).

### F2 – Svenska tecken visas fel i Windows-terminalen
- **Reproduktion:** Kör `passagesystem.exe` i PowerShell eller cmd.
- **Observation:** "Öppna dörren" visas som `Ã–ppna dÃ¶rren`. I CLions inbyggda terminal ser det rätt ut.
- **Orsak:** Källkoden är sparad i UTF-8, men Windows-konsolen använder som standard teckentabellen 850/437.
- **Status:** Öppen.

**Nästa steg:** Säker inmatning (åtgärda F1) och rätta teckenkodningen (F2).

**Commits:**
- `feat: lägg till struct Card och dynamisk CardList`
- `feat: lägg till och lista kort i menyn`
- `docs: dokumentera datamodell och kända fel F1, F2`

---

## Dag 3 – Säker inmatning

**Mål:** Åtgärda F1 och F2. All inmatning ska vara längdbegränsad och validerad.

**Gjort:**
- Ny modul `input.h` / `input.c`:
  - `read_line()` skriver prompten, anropar `fflush(stdout)` och läser en rad med `fgets` (max `size-1` tecken). Radbrytningen tas bort med `strcspn`.
  - `read_int()` läser en rad, tolkar den med `strtol` och kontrollerar att hela strängen är ett tal (`*end == '\0'`), att det inte blev overflow (`errno == ERANGE`) och att värdet ligger inom `[min, max]`. Vid fel frågar den igen.
- Menyn använder `read_int("Val: ", 1, 6, ...)`. Därför kan `switch` aldrig få ett ogiltigt värde.
- `add_card` använder `read_line` och avvisar tomt kortnummer.
- `setup_console()` anropar `SetConsoleOutputCP(CP_UTF8)` på Windows (inom `#ifdef _WIN32`).

**Designval – varför inte `scanf`?**
`scanf` lämnar kvar tecken i bufferten när läsningen misslyckas, och det är svårt att begränsa längden på ett säkert sätt. Med `fgets` läses alltid en hel rad i taget och bufferten kan inte skrivas över. Valideringen görs sedan på strängen.

### F1 – Åtgärdad
- **Åtgärd:** `scanf("%d")` ersattes med `read_int()`.
- **Kontroll:** Indata `a`, `99`, `3` gav "Ange ett heltal.", "Värdet måste vara mellan 1 och 6." och sedan menyval 3. Ingen loop.

### F2 – Åtgärdad
- **Åtgärd:** `SetConsoleOutputCP(CP_UTF8)` i början av `main`.
- **Kontroll:** Menyn visar "Öppna dörren på distans" korrekt i PowerShell och cmd.

**Observation (inte åtgärdat än):** Om jag matar in ett kortnummer med 20 siffror sparas bara de första 16, och resten (`7890`) dyker upp som menyval ("Värdet måste vara mellan 1 och 6."). Jag trodde att `fgets` skulle lösa det, men den läser bara upp till buffertens storlek och lämnar resten i stdin. Lägger in det i backloggen.

**Nästa steg:** Validera kortnummer och förhindra dubbletter.

**Commits:**
- `feat: inmatningsmodul med fgets och strtol`
- `fix(F1): ersätt scanf i menyn med read_int`
- `fix(F2): sätt UTF-8 som teckentabell i Windows-konsolen`
