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

---

## Dag 4 – Validering av kortnummer och dubblettkontroll

**Mål:** Bara giltiga kortnummer ska kunna registreras, och samma nummer får inte finnas två gånger.

### F3 – Dubbletter kunde registreras
- **Reproduktion:** Menyval 3 → `0042`, menyval 3 → `0042` igen, menyval 2.
- **Observation:** Kortet `0042` listades två gånger. Det bryter mot kravet "Samma kortnummer får inte registreras mer än en gång".
- **Orsak:** `card_list_add` lade alltid till kortet. Ingen sökning gjordes först.
- **Åtgärd:** Ny funktion `card_list_find()` som går igenom arrayen linjärt och jämför med `strcmp`. `add_card` i `main.c` anropar den före `card_list_add`.
- **Kontroll:** Samma indata ger nu "Kort 0042 finns redan i registret." och kortet listas bara en gång.

**Gjort i övrigt:**
- `card_number_is_valid()` kräver 4–16 tecken med bara siffror. Tecknet castas till `unsigned char` innan det skickas till `isdigit()`, eftersom negativa `char`-värden (t.ex. `ä` i UTF-8) annars ger odefinierat beteende.
- `CARD_NUMBER_MIN_LEN` (4) har lagts till i `card.h`.

**Designval:** Linjär sökning, O(n), räcker för ett register med några hundra kort. En sorterad array med binärsökning eller en hashtabell vore snabbare men gör koden mer komplex. Det är inte motiverat för den här datamängden.

**Test (manuellt):**

| Indata | Förväntat | Faktiskt |
|--------|-----------|----------|
| `0042` två gånger | Andra försöket avvisas | OK |
| `12ab` | "Ogiltigt kortnummer" | OK |
| `123` (3 tecken) | "Ogiltigt kortnummer" | OK |
| 20 siffror | Avvisas | **Avvikelse:** de första 16 sparas och resten blir menyval (se observation dag 3) |

**Nästa steg:** Ändra behörighet.

**Commits:**
- `feat: validera kortnummer (4-16 siffror)`
- `fix(F3): förhindra dubbletter med card_list_find`

---

## Dag 5 – Ändra behörighet

**Mål:** Det ska gå att ge och återkalla behörighet utan att ta bort kortet.

**Gjort:**
- `read_yes_no()` i `input.c` godtar bara `j`/`J`/`n`/`N` och frågar igen vid annat svar.
- Menyval 4 `change_access()`: söker kortet med `card_list_find`, visar nuvarande status, frågar efter ny status och uppdaterar `has_access`.
- `add_card()` frågar nu om kortet ska ha behörighet direkt.

**Designval:** Användaren svarar på frågan "Ska kortet ha behörighet? (j/n)" i stället för att behörigheten bara växlas (toggle). Då blir resultatet alltid det användaren avsåg, även om hen inte vet vilken status kortet hade innan.

**Test (manuellt):**

| Indata | Förväntat | Faktiskt |
|--------|-----------|----------|
| Lägg till `0042`, svara `x` och sedan `j` | "Svara j eller n.", sedan tillagt med behörighet | OK |
| Ändra behörighet för `9999` (finns inte) | "Kort 9999 finns inte i registret." | OK |
| Ändra `1111` till `J` | Behörighet beviljad, listas som "Ja" | OK |
| Ändra `0042` till `n` | Behörighet återkallad, listas som "Nej" | OK |

**Problem/fel:** Inga nya fel. Observationen om för långa kortnummer (dag 3) finns kvar i backloggen.

**Nästa steg:** Dörr och statuslampa.

**Commits:**
- `feat: read_yes_no för j/n-frågor`
- `feat: ändra behörighet för befintligt kort`

---

## Dag 6 – Dörr och statuslampa

**Mål:** Menyval 1 ska öppna dörren på distans: grön status i tre sekunder och sedan släckt.

**Gjort:**
- Ny modul `door.h` / `door.c`:
  - `enum LampState { LAMP_OFF, LAMP_GREEN, LAMP_RED }` beskriver lampans tillstånd.
  - `struct Door` innehåller lampans tillstånd, om dörren är upplåst och hur många sekunder signalen ska visas.
  - `door_open_remote()` sätter grön lampa, väntar `DOOR_SIGNAL_SECONDS` (3) sekunder och släcker sedan lampan.
  - `sleep_seconds()` använder `Sleep()` på Windows och `nanosleep()` på POSIX, valt med `#ifdef _WIN32`.
- Ny struct `AccessSystem` i `main.c` samlar `CardList` och `Door`. Hela systemets tillstånd ligger alltså i en struct i `main`, och inga globala variabler behövs.

**Designval:**
- Lampan är en `enum` och inte en sträng eller ett `int`. Kompilatorn kan då varna om ett fall saknas i `switch`, och det går inte att råka sätta ett ogiltigt värde som `7`.
- Väntetiden ligger i `Door` (`signal_seconds`) och är inte hårdkodad i funktionen. Då kan testerna senare använda 0 sekunder och slippa vänta.

**Test (manuellt):**

| Indata | Förväntat | Faktiskt |
|--------|-----------|----------|
| Menyval 1 i PowerShell | `[LAMPA: GRÖN] Dörren är upplåst...` direkt, efter 3 s `[LAMPA: SLÄCKT] Dörren är låst.` | OK |
| Menyval 1 i CLions "Run"-fönster | Samma som ovan | **FEL – se F4** |

### F4 – Grön status syns inte förrän efter väntan
- **Reproduktion:** Kör programmet från CLion (Run ▶), välj 1.
- **Observation:** Ingenting visas i tre sekunder. Sedan kommer `[LAMPA: GRÖN] Dörren är upplåst...` och `[LAMPA: SLÄCKT]` samtidigt. Användaren ser alltså aldrig att lampan är grön. I PowerShell fungerar det.
- **Undersökning:** Texten `Dörren är upplåst...` slutar inte med `\n`. När stdout är kopplad till en pipe och inte till en riktig konsol (CLion använder en pipe) är stdout *fullt buffrad*. Texten ligger då kvar i bufferten tills den blir full, en radbrytning skrivs eller programmet läser från stdin. Jag verifierade detta genom att köra `passagesystem.exe | more` i cmd, vilket gav samma fel.
- **Status:** Öppen. Åtgärd planerad till dag 7.

**Nästa steg:** Simulera kortskanning (grön/röd lampa) och åtgärda F4.

**Commits:**
- `feat: door-modul med statuslampa (enum LampState)`
- `refactor: samla systemets tillstånd i struct AccessSystem`
- `feat: öppna dörren på distans i 3 sekunder`

---

## Dag 7 – Kortskanning och åtgärd av F4

**Mål:** Simulera en kortskanning. Ett behörigt kort ger grön status. Ett registrerat kort utan behörighet ger röd status. Ett okänt kort ger röd status och ett tydligt meddelande.

**Gjort:**
- `door_signal(door, state, message)` är en generell funktion som tänder lampan i vald färg, skriver ut meddelandet, väntar `signal_seconds` och sedan släcker lampan. `door_open_remote()` anropar nu bara `door_signal(..., LAMP_GREEN, ...)`, så samma logik finns inte på två ställen.
- `simulate_scan()` i `main.c`:

  | Fall | Lampa | Meddelande |
  |------|-------|------------|
  | Kortet finns och har behörighet | GRÖN | Åtkomst beviljad – dörren är upplåst. |
  | Kortet finns men saknar behörighet | RÖD | Åtkomst nekad – kortet saknar behörighet. |
  | Kortet finns inte | RÖD | OKÄNT KORT – kortet finns inte i registret. |
  | Tom inmatning | – | Inget kortnummer angivet. |

### F4 – Åtgärdad
- **Åtgärd:** `fflush(stdout)` anropas efter meddelandet och före `sleep_seconds()` i `door_signal()`. Meddelandet avslutas nu också med `\n`.
- **Kontroll:** I CLions Run-fönster och med `passagesystem.exe | more` syns `[LAMPA: GRÖN]` direkt. `[LAMPA: SLÄCKT]` kommer tre sekunder senare.
- **Lärdom:** Utdata som ska synas *innan* programmet väntar eller blockerar måste flushas. Det fungerade i PowerShell bara för att konsolen råkade vara radbuffrad.

**Test (manuellt):**

| Indata | Förväntat | Faktiskt |
|--------|-----------|----------|
| Skanna `0042` (behörig) | GRÖN + beviljad, släckt efter 3 s | OK |
| Skanna `1111` (ej behörig) | RÖD + nekad | OK |
| Skanna `9999` (okänt) | RÖD + "OKÄNT KORT" | OK |
| Skanna tom rad | "Inget kortnummer angivet." | OK |

**Status:** Alla funktionella krav från uppgiften är nu implementerade. 🎉

**Nästa steg:** Gå igenom koden kritiskt med strängare kompilatorvarningar och åtgärda observationen om för lång inmatning.

**Commits:**
- `refactor: generell door_signal för grön/röd status`
- `feat: simulera kortskanning`
- `fix(F4): flusha stdout innan dörren väntar`

---

## Dag 8 – Kodgranskning och strängare kompilatorvarningar

**Mål:** Alla funktioner är klara, så nu går jag igenom koden kritiskt innan nya funktioner läggs till.

### F5 – Varningar om jämförelse mellan signed och unsigned
- **Reproduktion:** Jag ändrade `-Wall` till `-Wall -Wextra -Wpedantic` i `CMakeLists.txt` och byggde om.
- **Observation:**
  ```
  card_list.c:70:23: warning: comparison of integer expressions of different
  signedness: 'int' and 'size_t' {aka 'long long unsigned int'} [-Wsign-compare]
     70 |     for (int i = 0; i < list->count; i++) {
  ```
  Samma varning kom på rad 80 (`card_list_find`).
- **Undersökning:** `count` är `size_t` (unsigned, 64 bitar på min dator) men loopvariabeln var `int` (signed, 32 bitar). Med fler än `INT_MAX` kort skulle `i` slå runt. Det händer inte i praktiken, men varningen är befogad och uppgiften kräver att bygget inte har oförklarade varningar.
- **Åtgärd:** Loopvariablerna ändrades till `size_t`. Antal kort skrivs ut med `%zu`.
- **Kontroll:** Bygget ger noll varningar med `-Wall -Wextra -Wpedantic`.
- **Lärdom:** `-Wall` slår *inte* på alla varningar. `-Wextra` borde ha funnits med från dag 1.

### F6 – Minnesläcka och trasigt tillstånd om `realloc` misslyckas
- **Hittat vid:** Kodgranskning. Det märktes inte vid körning eftersom `realloc` nästan aldrig misslyckas.
- **Felaktig kod (dag 2):**
  ```c
  list->capacity *= 2;
  list->items = realloc(list->items, list->capacity * sizeof(Card));
  if (list->items == NULL) {
      return false;
  }
  ```
- **Problem:**
  1. Om `realloc` returnerar `NULL` skrivs den **enda pekaren** till det gamla minnet över. Minnet läcker, och alla kort försvinner.
  2. `capacity` har redan dubblats, så listan påstår att den har plats som inte finns. Nästa anrop till `card_list_add` skriver då utanför minnet (odefinierat beteende).
  3. `card_list_free` anropar `free(NULL)`, vilket är ofarligt, men korten är redan borta.
- **Åtgärd:** En ny hjälpfunktion `ensure_capacity()` sparar resultatet av `realloc` i en temporär pekare och uppdaterar `items` och `capacity` först när anropet har lyckats. Funktionen hanterar också `capacity == 0`, så att listan kan växa även om `init` aldrig lyckades.
- **Kontroll:** Normalfallet testades genom att 6 kort lades till (kapaciteten växer från 4 till 8). Alla 6 listas. Felfallet testas automatiskt på dag 12.

**Övrigt:**
- `CMakeLists.txt` har nu stöd för MSVC (`/W4`) och ett val `-DPASSAGE_WERROR=ON` som gör varningar till fel.
- `card_list_print` skriver ut totalt antal kort.

**Commits:**
- `build: aktivera -Wextra -Wpedantic och val för -Werror`
- `fix(F5): använd size_t som loopindex`
- `fix(F6): spara realloc-resultat i temporär pekare`

---

## Dag 9 – Robust inmatning: för långa rader och EOF

**Mål:** Åtgärda observationen från dag 3 (för långa kortnummer) och se till att programmet aldrig fastnar, oavsett vad som skickas in på stdin.

### F7 – För lång inmatning läcker in i nästa fråga
- **Reproduktion:** Menyval 3, ange `12345678901234567890` (20 siffror).
- **Observation:** Programmet frågar inte efter något nytt. Det skriver direkt `Svara j eller n.` och registrerar sedan kortet `1234567890123456`. Kortet har alltså fått ett *annat* nummer än det jag skrev, utan någon varning.
- **Undersökning:** `fgets(buffer, 17, stdin)` läser högst 16 tecken. Resten, `7890\n`, ligger kvar i stdin och läses av nästa anrop till `read_line`, i det här fallet j/n-frågan. Felet är samma sorts fel som F1 men i en annan form: indata som inte konsumeras hamnar i nästa fråga.
- **Åtgärd:** `read_line` kontrollerar nu om bufferten innehåller `'\n'`. Om radbrytning saknas och vi inte är vid filslut läser `discard_rest_of_line()` och kastar resten av raden med `getchar()`. Funktionen returnerar då `INPUT_TOO_LONG`, så att anroparen kan skriva ett tydligt fel.
- **Kontroll:** Samma indata ger nu `För långt kortnummer. Ange högst 16 siffror.` och menyn visas igen. Inget kort registreras.

### F8 – Oändlig loop när stdin tar slut (EOF)
- **Reproduktion:** Kör programmet med indata från en fil eller en pipe som tar slut utan att `6` (Avsluta) har valts, t.ex. `echo 2 | passagesystem.exe`. Samma sak händer om man trycker Ctrl+Z (Windows) eller Ctrl+D (Linux) vid en fråga.
- **Observation:** `Val: Felaktig inmatning, försök igen.` skrivs ut om och om igen. På 1,5 sekunder skrevs **16 MB** text innan jag dödade processen.
- **Undersökning:** När stdin är stängd returnerar `fgets` alltid `NULL`. `read_int` och `read_yes_no` tolkade det som "fel inmatning, fråga igen" och loopade för evigt. Felet är allvarligt inför dag 12, eftersom automatiska tester kommer att mata programmet via en fil.
- **Följdfel:** I `add_card` ignorerades returvärdet från `read_yes_no`. Om den någon gång returnerade utan att ha satt `has_access` skulle variabeln vara oinitierad.
- **Åtgärd:**
  - Ny `enum InputResult { INPUT_OK, INPUT_EOF, INPUT_TOO_LONG }` ersätter de lösa `int`-returvärdena `0`/`-1`.
  - `read_int` och `read_yes_no` returnerar `INPUT_EOF` direkt i stället för att fråga igen.
  - Menyloopen i `main` avslutar kontrollerat vid `INPUT_EOF`. Minnet frigörs som vanligt.
  - `add_card` och `change_access` kontrollerar returvärdet från `read_yes_no` och avbryter vid EOF.
- **Kontroll:** `echo 2 | passagesystem.exe` listar korten, skriver `Inmatningen tog slut.` och avslutar med kod 0.

**Designval – `enum` i stället för magiska tal:** När funktionen bara returnerade `0` eller `-1` var det lätt att glömma vad `-1` betydde. Med `InputResult` syns det i koden vad som hände (`== INPUT_EOF`), och tre utfall kan särskiljas i stället för två.

**Test (manuellt):**

| Indata | Förväntat | Faktiskt |
|--------|-----------|----------|
| Lägg till `12345678901234567890` | "För långt kortnummer", inget kort registreras | OK |
| Lägg till `0042` direkt efter | Registreras normalt (resten av den långa raden har inte läckt in) | OK |
| `echo 2 \| passagesystem.exe` | Listar, "Inmatningen tog slut.", exit 0 | OK |
| `3`, `0042`, sedan EOF vid j/n-frågan | Inget kort läggs till, programmet avslutas | OK |
| Bygg med `-DPASSAGE_WERROR=ON` | Inga varningar | OK |

**Nästa steg:** Spara kortregistret i en fil så att det finns kvar vid nästa start (krav för VG).

**Commits:**
- `refactor: InputResult-enum i stället för int-returkoder`
- `fix(F7): kasta resten av för långa rader i read_line`
- `fix(F8): avsluta kontrollerat vid EOF i stället för att loopa`

---

## Dag 10 – Spara och läsa in kortregistret

**Mål:** Kortregistret ska finnas kvar när programmet startas igen (krav för VG).

**Gjort:**
- Ny modul `storage.h` / `storage.c`:
  - `storage_load()` läser filen rad för rad med `fgets` och tolkar varje rad med `sscanf`.
  - `storage_save()` skriver alla kort, ett per rad.
  - `enum StorageResult { STORAGE_OK, STORAGE_NOT_FOUND, STORAGE_IO_ERROR, STORAGE_NO_MEMORY }` gör att `main` kan skilja på "filen finns inte än" (normalt vid första start) och riktiga fel.
- `card_list_append()` lägger till ett färdigt `Card`. Den behövs eftersom kort som läses från fil ska behålla sitt *ursprungliga* datum. `card_list_add()` sätter alltid dagens datum och anropar nu `card_list_append()` internt.
- `AccessSystem` har fått fältet `data_path`. Filen kan anges som argument: `passagesystem [fil]`. Standard är `cards.txt`.
- Registret sparas direkt efter varje ändring (lägg till kort, ändra behörighet). `add_card` och `change_access` returnerar `true` när något har ändrats.
- `cards.txt` har lagts till i `.gitignore`, eftersom kortdata inte ska hamna i repot.

**Filformat:** Textfil med en rad per kort och fälten separerade med semikolon:
```text
0042;1;2026-11-10
1111;0;2026-11-10
```
Fälten är kortnummer, behörighet (`1`/`0`) och datum.

**Designval:**
- **Text i stället för binärfil (`fwrite` av hela `Card`).** En textfil går att läsa och felsöka i en vanlig editor. Den beror inte heller på hur kompilatorn lägger ut `struct Card` i minnet (padding och storlek på `bool` kan skilja mellan kompilatorer). Nackdelen är att varje rad måste tolkas och valideras, och det visade sig redan i dag vara den svåra delen.
- **Spara efter varje ändring i stället för vid avslut.** Om terminalen stängs med krysset eller Ctrl+C körs aldrig koden efter menyloopen. Då skulle alla ändringar sedan start försvinna. Registret är litet, så det kostar ingenting märkbart att skriva hela filen varje gång.

### F9 – Kortregistret "försvann" mellan CLion och PowerShell
- **Reproduktion:** Lägg till kort när programmet körs från CLion (Run ▶). Starta sedan `build\passagesystem.exe` från PowerShell i projektroten och lista korten.
- **Observation:** "Inga kort registrerade." Korten fanns kvar när jag körde från CLion igen.
- **Undersökning:** Den relativa sökvägen `cards.txt` utgår från programmets *arbetskatalog*, inte från platsen där `.exe`-filen ligger. CLion använder `cmake-build-debug/` som arbetskatalog, medan PowerShell använde projektroten. Det fanns alltså två olika `cards.txt`.
- **Åtgärd:**
  1. Programmet skriver vid start ut vilken fil som används och hur många kort som lästes in: `Kortregister: cards.txt (2 kort inlästa)`.
  2. Sökvägen kan anges som argument (`passagesystem.exe C:\data\cards.txt`). I CLion kan argumentet eller *Working directory* ställas in under *Run → Edit Configurations*.
  3. README beskriver hur sökvägen tolkas.
- **Kontroll:** Med samma argument från CLion och PowerShell läses samma fil in.

**Test (manuellt):**

| Indata | Förväntat | Faktiskt |
|--------|-----------|----------|
| Första start, ingen fil | "ny fil skapas när första kortet läggs till" | OK |
| Lägg till `0042` (j) och `1111` (n), avsluta, starta igen | "2 kort inlästa", samma behörighet och datum | OK |
| Ändra `1111` till behörig, starta igen | `1111` listas som "Ja" | OK |
| `passagesystem.exe annan.txt` | Läser/skriver `annan.txt` | OK |
| Handredigerad fil med felaktiga rader | Felaktiga rader avvisas med varning | **FEL – se nedan** |

**Observation (inte åtgärdad i dag):** Jag redigerade filen för hand för att se vad som händer med felaktigt innehåll. Programmet läste in `12ab` (ogiltigt kortnummer), samma `0042` två gånger, behörigheten `7` och datumet `igår`, utan någon varning. En rad med 23 siffror hoppades över, också det utan varning. Felhanteringen av filinnehåll är alltså i praktiken obefintlig. Uppgiften kräver att "felaktigt filinnehåll hanteras kontrollerat", så det här blir dag 11.

**Nästa steg:** Validering av filinnehåll och säkrare sparning.

**Commits:**
- `feat: storage-modul för att spara och läsa kortregistret`
- `feat: card_list_append för kort med befintligt datum`
- `feat: läs in registret vid start och spara efter varje ändring`
- `fix(F9): visa vilken fil som används och ta sökväg som argument`

---

## Dag 11 – Validering av filinnehåll och säker sparning

**Mål:** Felaktigt filinnehåll ska hanteras kontrollerat (VG-krav). En sparning som avbryts halvvägs får inte förstöra registret.

### F10 – Felaktigt filinnehåll lästes in utan varning
- **Reproduktion:** Se observationen från dag 10 (handredigerad fil med `12ab`, dubbletten `0042`, behörighet `7`, datum `igår`).
- **Undersökning:** `sscanf(line, "%16[^;];%d;%10s", ...)` kontrollerar bara att tre fält går att läsa, inte att innehållet är giltigt. `%d` godtar alla heltal, så `7` tolkades som `true`. `%16[^;]` klipper för långa kortnummer utan varning, alltså samma typ av fel som F7. Valideringen och dubblettkontrollen fanns bara i `add_card`, så data från filen kontrollerades aldrig.
- **Åtgärd:** Den nya funktionen `parse_card_line()` ersätter `sscanf`. Raden delas vid `;`, och varje fält kontrolleras för sig:

  | Fält | Regel | Kontroll |
  |------|-------|----------|
  | Kortnummer | 4–16 siffror | `card_number_is_valid()` (samma som vid inmatning) |
  | Behörighet | exakt `0` eller `1` | `strcmp` |
  | Datum | `ÅÅÅÅ-MM-DD`, månad 1–12, dag 1–31 | `date_is_valid()` |
  | Antal fält | exakt 3 | `strchr` |

  Dessutom gäller följande:
  - Dubbletter avvisas med `card_list_find()`.
  - För långa rader upptäcks, och resten av raden kastas.
  - `\r` tas bort, så filer med Windows-radslut (CRLF) fungerar.
  - Tomma rader ignoreras.
  - Varje avvisad rad skrivs ut på stderr med radnummer och orsak.
  - `StorageReport { loaded, skipped }` ger en sammanfattning.
- **Kontroll:** Testfilen med 12 rader gav 9 varningar och 2 inlästa kort (se tabellen nedan).

**Designval – hoppa över felaktiga rader:** En enstaka trasig rad ska inte göra hela systemet oanvändbart. Programmet startar därför med de giltiga korten och varnar tydligt. Originalfilen sparas som `<fil>.bak` med `storage_backup()`, så att de felaktiga raderna kan rättas för hand och inte försvinner vid nästa sparning. Om filen har innehåll men inte en enda giltig rad är det troligen fel fil. Då returneras `STORAGE_BAD_FORMAT`, och programmet avslutas utan att skriva något.

### Säker sparning via temporär fil
Tidigare öppnades `cards.txt` direkt med `fopen(path, "w")`. Det tömmer filen direkt, så om programmet avbröts eller disken blev full mitt i skrivningen blev registret tomt eller halvt.

Nu skriver `storage_save()` först till `cards.txt.tmp`. Returvärdena från `fprintf` och `fclose` kontrolleras (vid full disk syns felet ofta först vid `fclose`). Först när allt har lyckats ersätter den temporära filen den riktiga. Om något går fel tas `.tmp` bort och den gamla filen finns kvar.

### F11 – Andra sparningen misslyckades på Windows
- **Reproduktion:** Börja i en tom katalog och lägg till två kort i rad.
- **Observation:** Första kortet sparades. Vid det andra kom `VARNING: Kunde inte spara till cards.txt`, och filen innehöll bara det första kortet.
- **Undersökning:** På POSIX ersätter `rename()` målfilen. C-standarden säger att det är implementationsdefinierat vad som händer om målfilen redan finns, och på Windows returnerar `rename()` fel. Vid första sparningen fanns ingen fil, så felet syntes inte förrän vid den andra.
- **Alternativ:**
  1. `remove()` följt av `rename()`. Det är enkelt, men under ett kort ögonblick finns ingen fil alls.
  2. `MoveFileExA` med `MOVEFILE_REPLACE_EXISTING` på Windows och `rename()` på övriga system. Ersättningen sker i ett steg.
- **Åtgärd:** Alternativ 2, valt med `#ifdef _WIN32` i hjälpfunktionen `replace_file()`. Det är samma mönster som `sleep_seconds()` i `door.c`.
- **Kontroll:** Lägg till två kort och ändra sedan en behörighet. Inga varningar visas, filen innehåller båda korten med rätt status och ingen `.tmp`-fil ligger kvar.
- **Lärdom:** En enda körning räcker inte som test. Felet syntes först när filen redan fanns.

### F12 – Första raden avvisades i filer från Notepad/PowerShell
- **Reproduktion:** Skapa testfilen med PowerShell (`Set-Content -Encoding utf8`) eller spara den i Notepad som "UTF-8 med BOM".
- **Observation:** `trasig.txt rad 1: ogiltigt kortnummer`, trots att raden var `0042;1;2026-11-10`. Övriga rader lästes korrekt.
- **Undersökning:** Jag skrev ut de första byten i filen med PowerShell (`Get-Content -Encoding Byte -TotalCount 6`). Före `0042` låg tre osynliga byte, en så kallad byte order mark (BOM). De hamnade först i kortnumret, så `card_number_is_valid()` avvisade det med rätta. Filvalideringen från F10 gjorde alltså sitt jobb, men programmet var för strikt mot ett vanligt filformat.
- **Åtgärd:** `skip_utf8_bom()` läser de tre första byten direkt efter `fopen`. Om de är en BOM hoppas de över, annars används `rewind()`.
- **Kontroll:** Samma fil ger nu inget fel på rad 1. `0042` läses in, och dubbletten på rad 3 avvisas i stället (korrekt).

**Test (manuellt):**

| Indata | Förväntat | Faktiskt |
|--------|-----------|----------|
| Lägg till två kort i rad, ändra behörighet | Alla ändringar sparas, ingen `.tmp` kvar | **FEL F11**, OK efter åtgärd |
| Fil med 12 rader: 2 giltiga, 9 felaktiga, 1 tom | 2 inlästa, 9 varningar med radnummer, `.bak` skapas | OK |
| Samma fil sparad med BOM | Rad 1 läses in | **FEL F12**, OK efter åtgärd |
| Fil som bara innehåller text | "innehåller inga giltiga kort", exit 1, filen orörd | OK |
| Tom fil (0 byte) | "0 kort inlästa", programmet startar | OK |
| Sökvägen är en katalog | "Kunde inte läsa", exit 1 | OK |
| Bygg med `-DPASSAGE_WERROR=ON` | Inga varningar | OK |

**Observation:** När jag av misstag startade programmet med `README.md` som datafil lästes två kort in. README innehåller nämligen exempelraderna från avsnittet om filformat, och de är giltiga. Övriga rader avvisades med varning och originalet sparades som `.bak`, så inget gick förlorat. Beteendet är alltså korrekt, men det visar att det enkla textformatet inte har något sätt att känna igen "rätt" fil. En rubrikrad, t.ex. `# passagesystem v1`, skulle lösa det. Det läggs i backloggen.

**Nästa steg:** Automatiska tester, så att alla dessa fall kan köras om efter varje ändring.

**Commits:**
- `fix(F10): validera varje rad i datafilen och avvisa dubbletter`
- `feat: säkerhetskopia (.bak) när felaktiga rader hoppas över`
- `feat: spara via temporär fil så att registret inte kan bli halvskrivet`
- `fix(F11): ersätt befintlig fil med MoveFileExA på Windows`
- `fix(F12): hoppa över UTF-8 BOM i början av datafilen`

---

## Dag 12 – Automatiska tester

**Mål:** Alla fall som hittills testats för hand ska kunna köras om automatiskt efter varje ändring. Hittills har varje ny åtgärd riskerat att förstöra en tidigare.

**Gjort:**
- `CMakeLists.txt` har byggts om:
  - All kod utom `main.c` byggs som det statiska biblioteket `passage_core`. Programmet och testerna länkar mot **samma** kod.
  - Funktionen `passage_warnings()` ger alla mål samma varningsflaggor.
  - `enable_testing()` och `add_test()` gör att testerna körs med `ctest`.
- Ny katalog `tests/` med ett eget minimalt testramverk (inga externa beroenden):
  - `test_util.h`: makrot `CHECK(stats, villkor)` räknar kontroller och fel och skriver fil och rad vid fel. Körningen fortsätter, så att alla fel syns på en gång. Räknarna ligger i `struct TestStats`, som skickas runt. Kravet "inga globala variabler" gäller alltså även testkoden.
  - `test_card_list.c`: validering av kortnummer (gränserna 3/4/16/17 tecken, bokstäver, mellanslag, å/ä/ö), tillväxt 4 → 8 → 16 med kontroll att korten finns kvar efter `realloc`, sökning (inklusive att ett prefix inte räcker), `card_list_append` och felfallet där listan inte kan växa (F6).
  - `test_storage.c`: spara och läsa tillbaka, två sparningar i rad (F11), tomt register, saknad fil, felaktiga rader och dubbletter (F10), CRLF, BOM (F12), fil utan giltiga rader och säkerhetskopia.
  - `test_input.c`: stdin kopplas om till en fil med `freopen`. Testerna täcker kortnummer på 4, 16 och 17 tecken, att resten av en för lång rad inte läcker (F7), menyinmatning med bokstäver, tal utanför intervallet och tal följt av text (F1), gränsvärdena 1 och 6, j/n-frågor och EOF (F8).

**Designval – eget testramverk i stället för t.ex. Unity eller CMocka:** Ett externt ramverk måste laddas ner eller läggas in i repot. Då blir bygget beroende av nätverk eller av en extra katalog med främmande kod. Det enda som behövs här är att räkna kontroller och rapportera fil och rad, och det räcker med ett makro på tio rader. Om projektet växer är CMocka det naturliga nästa steget, eftersom det också kan ersätta `malloc` för att testa minnesfel på riktigt.

**Designval – testa det första felfallet för realloc utan att ersätta malloc:** För att testa F6 sätts `capacity` till ett så stort värde (`SIZE_MAX / sizeof(Card)`) att nästa storlek inte kan allokeras. Testet kontrollerar att `card_list_add` returnerar `false` och att `items` och `capacity` är oförändrade. Lösningen är lite konstgjord, men den testar exakt den kodväg som F6 handlade om.

### F13 – Kortnummer med exakt 16 siffror avvisades
- **Hittat av:** Det automatiska testet `test_card_number_lengths`. Första körningen gav `88 kontroller, 2 fel`:
  ```
  FEL tests/test_input.c:26: read_line("", number, sizeof number) == INPUT_OK
  FEL tests/test_input.c:27: strcmp(number, "1234567890123456") == 0
  ```
- **Reproduktion i programmet:** Menyval 3 och kortnumret `1234567890123456`. Programmet svarar `För långt kortnummer. Ange högst 16 siffror.`, alltså ett meddelande som säger emot sig självt.
- **Undersökning:** Bufferten i `main.c` är `CARD_NUMBER_MAX_LEN + 1` = 17 byte. `fgets` läser högst 16 tecken plus `'\0'`. Med exakt 16 siffror fylls bufferten, och `'\n'` ligger kvar i stdin. Åtgärden för F7 (dag 9) tolkade "ingen radbrytning i bufferten" som "för lång rad". Det stämmer för 17 tecken eller fler, men inte för exakt 16.
- **Varför syntes det inte tidigare?** På dag 9 testade jag bara 4 och 20 siffror, alltså klart innanför och klart utanför gränsen. Det exakta gränsvärdet testades aldrig. Felet infördes alltså av åtgärden för ett annat fel. Det är precis den typ av regression som automatiska tester ska fånga.
- **Alternativ:**
  1. Göra bufferten i `main.c` en byte större (`+ 2`). Det fungerar, men varje anropare måste komma ihåg det, och felet kommer tillbaka nästa gång någon skriver `+ 1`.
  2. Låta `read_line` titta på nästa tecken: om det är `'\n'` eller EOF fick raden plats exakt.
- **Åtgärd:** Alternativ 2, eftersom felet då åtgärdas på ett ställe och gäller alla anropare. `read_line` läser ett tecken till med `getchar()` och klassar raden som för lång bara om det tecknet varken är `'\n'` eller EOF.
- **Kontroll:** `TOTALT: 88 kontroller, 0 fel - OK`. I programmet registreras ett 16-siffrigt kort, och 17 siffror ger fortfarande "För långt kortnummer".
- **Lärdom:** Gränsvärdestestning betyder att testa *på* gränsen (16 och 17), inte bara på var sin sida om den (4 och 20).

**Testresultat:**

| Testsvit | Kontroller | Fel före F13-åtgärd | Fel efter |
|----------|-----------:|--------------------:|----------:|
| card_list | 35 | 0 | 0 |
| storage | 27 | 0 | 0 |
| input | 26 | 2 | 0 |
| **Totalt** | **88** | **2** | **0** |

**Nästa steg:** Refaktorera `main.c`. Menyval och logik för kortskanning bör ligga i en egen modul, så att även de kan testas automatiskt.

**Commits:**
- `build: bibliotek passage_core och CTest`
- `test: enhetstester för card_list, storage och input`
- `fix(F13): godkänn rad som fyller bufferten exakt i read_line`

---

## Dag 13 – Refaktorering och kodgranskning

**Mål:** `main.c` hade vuxit till nästan 250 rader med meny, dialoger, beslut om kortskanning och filhantering. Uppgiften säger att huvudfunktionen ska *samordna* och inte innehålla all logik. Beslutet om kortskanning (grön, röd eller okänt kort) gick inte heller att testa automatiskt, eftersom det låg ihop med utskrifter och tre sekunders väntan.

**Gjort:**
- Ny modul `access.h` / `access.c`:
  - `AccessSystem` flyttades hit från `main.c`, så att andra moduler (och testerna) kan använda den.
  - `enum AccessDecision { ACCESS_GRANTED, ACCESS_DENIED, ACCESS_UNKNOWN_CARD }`.
  - `access_check()` är en *ren* funktion: den fattar bara beslutet, utan utskrifter och utan väntan.
  - `access_lamp()` och `access_message()` översätter beslutet till lampfärg och text.
  - `access_scan()` kopplar ihop beslutet med dörren (`door_signal`).
- Ny modul `menu.h` / `menu.c`:
  - `menu_run()` innehåller menyloopen. Handlers för varje menyval: `cmd_add_card`, `cmd_change_access`, `cmd_scan_card`.
  - `enum MenuChoice { MENU_OPEN_DOOR = 1, ..., MENU_QUIT }` ersätter siffrorna `1`–`6` i `switch` och i `read_int`. Menytexten skrivs ut med samma konstanter, så att numren i menyn och i koden inte kan glida isär.
  - `switch` över `MenuChoice` har **ingen** `default`. Om ett nytt menyval läggs till i enumen men glöms i `switch` varnar `-Wswitch` (ingår i `-Wall`).
  - Förbättring: om behörigheten ändras till samma värde som den redan har skrivs "Ingen ändring" ut, och filen skrivs inte i onödan.
- `main.c` är nu runt 90 rader: konsol, initiering, inläsning, `menu_run()` och städning.
- Nya tester i `test_access.c`: alla tre besluten, att `"42"` inte matchar `"0042"`, att behörighet kan återkallas och ges igen utan att kortet tas bort, och att dörren är låst och lampan släckt efter en skanning. Där används `door_init(&door, 0)`, så att testet inte väntar. Det designvalet gjordes redan på dag 6 och gav nu resultat.

**Designval – ren beslutsfunktion:** Genom att skilja *beslutet* (`access_check`) från *presentationen* (`door_signal`) kan den viktigaste affärsregeln testas med vanliga `CHECK`-anrop. Alternativet hade varit att fånga stdout och leta efter `[LAMPA: GRÖN]` i texten. Det är skört (testet går sönder om texten ändras) och långsamt (tre sekunder per test).

### F14 – Heltalsöverspill i storleksberäkningen för realloc
- **Hittat vid:** Kodgranskning av `ensure_capacity()` under refaktoreringen.
- **Felaktig kod:**
  ```c
  new_capacity = list->capacity * 2;
  new_items = realloc(list->items, new_capacity * sizeof(Card));
  ```
- **Problem:** `size_t` slår runt i stället för att ge fel. Om `capacity` är tillräckligt stor blir `new_capacity * sizeof(Card)` större än `SIZE_MAX` och slår runt till ett **litet** tal. Då *lyckas* `realloc` med ett för litet block, `capacity` sätts ändå till det stora värdet och nästa `card_list_add` skriver utanför minnet. I praktiken krävs miljarder kort, så felet kan inte inträffa vid normal användning. Men det är just den sortens fel som F6 skulle skydda mot, och kontrollen kostar en rad.
- **Varför fångade inte testet från dag 12 felet?** Testet `test_grow_failure_keeps_list` använde `capacity = SIZE_MAX / sizeof(Card)`. Då slår multiplikationen runt till ett tal nära `SIZE_MAX`, som fortfarande är för stort för `realloc`, så testet gick igenom av en slump. Med `capacity = SIZE_MAX / 2 / sizeof(Card) + 1` blir resultatet i stället mindre än `sizeof(Card)`.
- **Åtgärd:** `if (list->capacity > SIZE_MAX / 2 / sizeof(Card)) return false;` före multiplikationen. Kontrollen görs med division, som inte kan slå runt.
- **Kontroll:** Nytt test `test_grow_size_overflow` med just den kapaciteten. `card_list_add` returnerar `false`, och `items` och `capacity` är oförändrade.
- **Lärdom:** Ett test som går igenom bevisar inte att koden är rätt, bara att just det fallet fungerar. Testdata måste väljas så att det felaktiga beteendet faktiskt syns.

**Test:**

| Test | Förväntat | Faktiskt |
|------|-----------|----------|
| Automatiska tester (4 sviter, 115 kontroller) | 0 fel | OK |
| Hela flödet i programmet: lägg till, ändra behörighet, skanna tre kort, lista, avsluta | Samma beteende som före refaktoreringen | OK |
| Ändra `1111` till `n` när kortet redan saknar behörighet | "Ingen ändring", filen skrivs inte | OK |
| Bygg med `-DPASSAGE_WERROR=ON` | Inga varningar | OK |

**Nästa steg:** Teknisk rapport (uppgift 3) baserad på dagboken.

**Commits:**
- `refactor: flytta AccessSystem och beslut om kortskanning till access-modul`
- `refactor: flytta meny och menyval till menu-modul, enum MenuChoice`
- `test: tester för access_check och access_scan`
- `fix(F14): förhindra heltalsöverspill i ensure_capacity`

---

## Dag 14 – Teknisk rapport

**Mål:** Skriva ett utkast till den tekniska rapporten (uppgift 3) utifrån dagboken, testerna och Git-historiken.

**Gjort:**
- `docs/teknisk_rapport.md` med samtliga avsnitt som uppgiften kräver: sammanfattning, krav och avgränsning, design och konstruktion, bygg och körning, testmetod och testresultat (14 testfall och en fallstudie av F13), spårbarhetsmatris samt arbetssätt och reflektion.
- Kraven numrerades: K1–K7 (funktionella) och Q1–Q5 (kvalitet). Varje fel F1–F14 kopplades till krav, upptäcktsdag, åtgärdsdag och commit.
- Felen grupperades efter var de uppstod. Resultatet blev tydligt: 8 av 14 fel gällde inmatning eller filer, och bara ett (F3) var ett rent logikfel.

### Lucka i testtäckningen upptäckt via spårbarhetsmatrisen
När matrisen fylldes i saknade **K1 (öppna dörren på distans)** ett automatiskt test. Det enda testet var manuellt (T1), och dörrens tillstånd efter fjärröppning kontrollerades bara indirekt via `access_scan`. Kravet på exakt tre sekunder kontrollerades inte alls automatiskt.

- **Åtgärd:** Ny testsvit `tests/test_door.c`:
  - `DOOR_SIGNAL_SECONDS == 3` och `door_init` ger släckt lampa och låst dörr.
  - Efter `door_open_remote` och `door_signal(..., LAMP_RED, ...)` (med 0 s väntan) är lampan släckt och dörren låst igen.
- **Resultat:** `TOTALT: 123 kontroller, 0 fel - OK` (tidigare 115).
- **Lärdom:** Spårbarhetsmatrisen är inte bara dokumentation. Att tvingas fylla i kolumnen "Testfall" för varje krav visade en lucka som annars inte hade märkts.

**Insamlade fakta till rapporten:**

| Uppgift | Värde |
|---------|-------|
| Kompilator | GCC 16.1.0 (MSYS2 MinGW-w64) |
| CMake | 4.4.3 |
| Operativsystem | Windows 11 (10.0.26300) |
| Rader produktionskod (`src/` + `include/`) | 981 |
| Rader testkod (`tests/`) | 457 |
| Automatiska kontroller | 123 i 5 sviter |

**Nästa steg:** Gå igenom rapporten, slutlig README, tagga `v1.0` och exportera rapporten till PDF.

**Commits:**
- `test: testsvit för dörren (K1)`
- `docs: utkast till teknisk rapport`

---

## Dag 15 – Slutgranskning, version 1.0 och inlämning

**Mål:** Kontrollera att allt som lämnas in stämmer överens: koden, testerna, README och rapporten. Därefter tagga version 1.0 och exportera rapporten till PDF.

**Gjort:**

### 1. Rapporten mot koden
Alla funktions-, typ- och filnamn som nämns i rapporten söktes upp i `src/`, `include/` och `tests/` (37 namn). Samtliga fanns, så rapporten beskriver den kod som faktiskt lämnas in och ingen äldre version.

### 2. Bygge från ren utcheckning
Projektet kopierades till en tom katalog utan byggfiler och byggdes från början, för att utesluta att något bara fungerar tack vare gamla filer i `build/`.

| Konfiguration | Flaggor | Varningar | `ctest` |
|---------------|---------|-----------|---------|
| Debug | `-DPASSAGE_WERROR=ON` | 0 | 100 % (123 kontroller, 0 fel) |
| Release | `-DCMAKE_BUILD_TYPE=Release -DPASSAGE_WERROR=ON` | 0 | 100 % (123 kontroller, 0 fel) |

Release bygger med `-O3 -DNDEBUG`. Med optimering analyserar GCC koden djupare och kan ge varningar som inte syns i Debug (till exempel variabler som kanske används oinitierade). Inga nya varningar dök upp.

### 3. Slutlig README
- Status ändrad till **Klar – v1.0**.
- Nytt avsnitt **Testresultat (v1.0)** med antal kontroller per svit och hur testerna körs.
- Nytt avsnitt **Förbättringar efter testning** (VG-krav). Där sammanfattas vad testningen ledde till: robust inmatning (F7, F8, F13), validering av fil och säker sparning (F10–F12) samt överflödsskydd (F14).
- Avsnittet "Kända fel" bytte namn till **Fel som hittats och åtgärdats**, eftersom alla fel F1–F14 är åtgärdade.
- Nytt avsnitt **Kända begränsningar**: bara testat på Windows, datum valideras inte fullt ut (`2026-02-31` godkänns), kort kan inte tas bort och datafilen är inte skyddad mot två samtidiga instanser.

### 4. Rapporten i PDF
Rapporten skrivs i Markdown (`docs/teknisk_rapport.md`) och exporterades till `docs/teknisk_rapport.pdf` genom att göra om den till HTML och skriva ut den med webbläsaren.

**Observation:** I den första PDF:en syntes två formateringsfel:
- Fetstil som innehöll kod (t.ex. **`access_check`**) visades med synliga `**`.
- I tabellcellen för T9 visades `echo 2 \| ...` med ett omvänt snedstreck.

**Åtgärd:** Kodavsnitt plockas nu ut innan fetstil och tabeller tolkas, och sätts tillbaka efteråt. Ett omvänt snedstreck före `|` tas bort inne i tabellceller.

**Kontroll:** Den genererade HTML-filen innehåller 0 kvarvarande `**` och 0 `\|`. PDF:en är cirka 11 sidor.

Detta räknas inte som ett fel i programmet (inget F-nummer). Lärdomen är ändå densamma som för F12: det som ser rätt ut i källfilen behöver inte se rätt ut i det som läsaren faktiskt får. Därför ska slutprodukten alltid kontrolleras, inte bara källfilen.

### 5. Version 1.0
```
git tag -a v1.0 -m "Passagesystem v1.0 - inlämning"
git push origin main --tags
```
Taggen gör det möjligt att se exakt vilken kod rapporten och testresultaten gäller, även om repot ändras senare.

**Insamlat slutresultat:**

| Mått | Värde |
|------|-------|
| Funktionella krav (K1–K7) | 7 av 7 uppfyllda och testade |
| Kvalitetskrav (Q1–Q5) | 5 av 5 uppfyllda |
| Fel hittade och åtgärdade | 14 (F1–F14), 0 kända kvarvarande |
| Automatiska kontroller | 123 i 5 sviter, 0 fel |
| Manuella testfall i rapporten | 14 (T1–T14) |
| Kompilatorvarningar (`-Wall -Wextra -Wpedantic`) | 0 |

### Sammanställning av hela projektet

| Dag | Innehåll | Fel hittade | Fel åtgärdade |
|-----|----------|-------------|---------------|
| 1 | Projektstart, CMake och huvudmeny | – | – |
| 2 | `Card`, dynamisk array, lägg till och lista | F1, F2 | – |
| 3 | Säker inmatning med `fgets` | F7 (observation) | F1, F2 |
| 4 | Validering av kortnummer och dubblettkontroll | F3 | F3 |
| 5 | Ändra behörighet | – | – |
| 6 | Dörr och statuslampa (3 s) | F4 | – |
| 7 | Kortskanning | – | F4 |
| 8 | Kodgranskning och strängare varningar | F5, F6 | F5, F6 |
| 9 | För långa rader och EOF | F8 | F7, F8 |
| 10 | Spara och läsa in registret | F9, F10 | F9 |
| 11 | Validering av fil och säker sparning | F11, F12 | F10, F11, F12 |
| 12 | Automatiska tester (CTest) | F13 | F13 |
| 13 | Refaktorering: `access` och `menu` | F14 | F14 |
| 14 | Teknisk rapport och test för dörren | – | – |
| 15 | Slutgranskning, README, PDF och `v1.0` | – | – |

**Reflektion efter 15 dagar:**
- De flesta felen hittades när jag *använde* programmet på fel sätt med flit, inte när jag skrev koden. Inmatning och filer, alltså gränsen mot omvärlden, stod för över hälften av felen.
- De automatiska testerna kom för sent (dag 12). Hade de funnits från dag 3 hade F7, F8 och F13 troligen hittats direkt när inmatningskoden skrevs.
- Att skriva dagbok varje dag gjorde rapporten mycket lättare. Fallstudien, spårbarhetsmatrisen och tabellen över felen kunde byggas direkt från anteckningarna i stället för ur minnet.

**Commits:**
- `docs: slutlig README med testresultat och kända begränsningar`
- `docs: teknisk rapport slutversion + PDF`
- `chore: tagga v1.0`
