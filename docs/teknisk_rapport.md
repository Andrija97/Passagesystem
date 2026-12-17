# Teknisk rapport – Passagesystem i C

**Kurs:** Programmering i C – Examinerande moment 3 (Teknisk dokumentation och reflektion)
**Underlag:** Examinerande moment 1, passagesystemet i C
**Repository:** <https://github.com/Andrija97/Passagesystem> – rapporten avser taggen `v1.0`
**Version:** Slutversion, avser kod-version `v1.0`

---

## 1. Sammanfattning

Ett företag styr en dörr med passerkort och behöver ett administrationsprogram för korten. Programmet är skrivet i standard-C (C11) och körs i terminalen. Kortläsare, dörr och statuslampa simuleras med text. Man kan öppna dörren på distans, lista, lägga till och ändra behörighet för kort samt simulera en kortskanning som ger grön eller röd status.

Lösningen är uppdelad i sex moduler med var sitt ansvar. Korten lagras i en dynamiskt växande array (`malloc`/`realloc`/`free`) och sparas i en textfil som valideras rad för rad vid start. All inmatning läses som hela rader med `fgets` och valideras innan den används.

Resultatet uppfyller samtliga funktionella krav och VG-kravet på fillagring. Programmet byggs utan varningar med `-Wall -Wextra -Wpedantic`, och 123 automatiska kontroller i fem testsviter går igenom. Under arbetet hittades och åtgärdades 14 fel (F1–F14). Tio av dem hittades vid manuell testning, två vid kodgranskning, ett av kompilatorn och ett av de automatiska testerna. Nästan alla fel uppstod i gränsen mellan programmet och omgivningen (stdin, filer, terminal, operativsystem), inte i kärnlogiken. Den viktigaste kvarvarande bristen är att programmet bara är testat på Windows.

---

## 2. Krav och avgränsning

### 2.1 Funktionella krav

| ID | Krav (egna ord) |
|----|-----------------|
| K1 | Dörren kan öppnas på distans. Lampan lyser grönt i tre sekunder och släcks sedan. |
| K2 | Alla kort kan listas med kortnummer, behörighet och registreringsdatum. |
| K3 | Ett nytt kort kan läggas till. Kortnumret behandlas som text (inledande nollor bevaras) och samma nummer kan inte registreras två gånger. |
| K4 | Behörigheten för ett befintligt kort kan ges eller återkallas utan att kortet tas bort. |
| K5 | En kortskanning kan simuleras. Behörigt kort ger grön status, registrerat kort utan behörighet ger röd status, och okänt kort ger röd status och ett tydligt meddelande. |
| K6 | Programmet kan avslutas kontrollerat, och allt minne frigörs. |
| K7 | (VG) Kortregistret sparas i fil och återställs vid nästa start. Filfel och felaktigt filinnehåll hanteras kontrollerat. |

### 2.2 Kvalitetskrav

| ID | Krav | Hur det mäts |
|----|------|--------------|
| Q1 | **Robust inmatning:** all inmatning är längdbegränsad och validerad. Programmet får inte krascha, fastna eller tolka indata fel. | Testfall med felaktig, för lång och tom inmatning samt EOF |
| Q2 | **Minnessäkerhet:** varje allokering kontrolleras, och ett misslyckat `realloc` får inte förstöra registret. | Kodgranskning och automatiska tester av felvägen |
| Q3 | **Inga globala variabler:** systemets tillstånd ligger i structs. | Kodgranskning (`AccessSystem` skapas i `main`) |
| Q4 | **Varningsfritt bygge** med `-Wall -Wextra -Wpedantic` (GCC/Clang) eller `/W4` (MSVC). | Bygge med `-DPASSAGE_WERROR=ON` |
| Q5 | **Läsbarhet och underhållbarhet:** tydligt ansvar per modul. `main` samordnar och innehåller ingen affärslogik. | Modulstruktur och automatiska tester per modul |

### 2.3 Avgränsning

Följande ingår **inte**: grafiskt gränssnitt, nätverk, fysisk kortläsare eller Arduino (enligt uppgiften), borttagning av kort (inget krav), flera dörrar, inloggning eller behörighetsnivåer för administratören, samtidig åtkomst till datafilen från flera program samt kryptering av datafilen.

---

## 3. Design och konstruktion

### 3.1 Moduler och ansvar

```text
            main.c  (samordnar: konsol, start, inläsning, meny, städning)
               |
            menu.c  (menyloop, en handler per menyval, sparar efter ändring)
          /    |     \
   input.c  access.c  storage.c
   (rader,  (beslut   (läsa/validera,
   tal, j/n) vid skann.) spara via .tmp)
               |    \      |
            door.c   card_list.c
          (lampa,   (dynamisk array,
           väntan)   sökning, validering)
```

| Modul | Ansvar | Viktiga funktioner |
|-------|--------|--------------------|
| `card_list` | Dynamisk array med kort, sökning och validering av kortnummer | `card_list_init`, `card_list_add`, `card_list_append`, `card_list_find`, `card_number_is_valid`, `card_list_free` |
| `door` | Simulerad dörr och statuslampa, plattformsoberoende väntan | `door_init`, `door_signal`, `door_open_remote` |
| `access` | Beslut vid kortskanning (ren funktion) och koppling till dörren | `access_check`, `access_scan` |
| `input` | Säker inmatning: hela rader, heltal i intervall, j/n | `read_line`, `read_int`, `read_yes_no` |
| `storage` | Läsa och validera datafilen, spara säkert, säkerhetskopia | `storage_load`, `storage_save`, `storage_backup` |
| `menu` | Menyloop och dialoger för varje menyval | `menu_run` |
| `main` | Startar och avslutar systemet | `main`, `load_cards` |

Alla moduler utom `main.c` byggs som det statiska biblioteket `passage_core`, som både programmet och testprogrammet länkar mot.

### 3.2 Viktiga datatyper

```c
typedef struct {                 /* card.h */
    char number[17];             /* 4-16 siffror + '\0', text för att bevara nollor */
    bool has_access;
    char added_date[11];         /* "ÅÅÅÅ-MM-DD" */
} Card;

typedef struct {                 /* card_list.h */
    Card  *items;                /* heap-allokerad array */
    size_t count;                /* antal använda platser */
    size_t capacity;             /* antal allokerade platser */
} CardList;

typedef struct {                 /* access.h - hela systemets tillstånd */
    CardList    cards;
    Door        door;            /* lampa (enum LampState), upplåst, signaltid */
    const char *data_path;
} AccessSystem;
```

Resultat från funktioner som kan misslyckas returneras som enum-värden i stället för `0`/`-1`: `InputResult` (OK, EOF, för lång), `StorageResult` (OK, saknas, I/O-fel, minnesfel, fel format) och `AccessDecision` (beviljad, nekad, okänt kort). Anroparen ser då i koden vad som hände, och kompilatorn kan varna om ett fall saknas i en `switch`.

### 3.3 Dataflöden

**Start:** `main` skapar `AccessSystem` på stacken → `card_list_init` allokerar 4 platser → `storage_load` läser filen rad för rad. Varje rad delas vid `;` och valideras: kortnummer, behörighet `0`/`1`, datum och dubblettkontroll. Giltiga kort läggs till med `card_list_append`, så att originaldatumet behålls. Felaktiga rader rapporteras med radnummer, och originalfilen kopieras till `.bak`.

**Lägg till kort:** `menu_run` → `cmd_add_card` → `read_line` (kortnummer) → `card_number_is_valid` → `card_list_find` (dubblett?) → `read_yes_no` → `card_list_add` (växer vid behov med `realloc`) → `storage_save` skriver till `cards.txt.tmp` och ersätter sedan `cards.txt`.

**Kortskanning:** `cmd_scan_card` → `read_line` → `access_scan` → `access_check` (`card_list_find` + `has_access`) → `door_signal(lampa, meddelande)` → `fflush(stdout)` → vänta `signal_seconds` → släck.

### 3.4 Designval

**D1 – Spara i textfil, inte binärfil.** Ett alternativ var att skriva hela `Card`-arrayen med `fwrite`. Det är kortare kod, men filen beror då på hur kompilatorn lägger ut structen i minnet (padding och storlek på `bool`), och den går inte att läsa eller rätta för hand. Textformatet `0042;1;2026-11-10` kräver i gengäld att varje rad tolkas och valideras. Det visade sig vara den svåraste delen (F10, F12), men det gav också en lösning där felaktigt innehåll kan rapporteras med radnummer och orsak.

**D2 – Hela rader med `fgets` i stället för `scanf`.** `scanf("%d")` lämnar kvar tecken i bufferten när läsningen misslyckas. Det orsakade F1, en oändlig loop om man skrev en bokstav i menyn. `read_line` läser alltid en hel rad, kastar resten om raden är för lång (F7) och skiljer på OK, för lång och EOF (F8). Valideringen görs sedan på strängen med `strtol` och `card_number_is_valid`. Nackdelen var att gränsfallet "raden fyller bufferten exakt" krävde en egen lösning (F13).

**D3 – Beslutet vid kortskanning är en ren funktion.** `access_check` returnerar bara ett beslut och varken skriver ut något eller väntar. `access_scan` kopplar sedan beslutet till dörren. Den viktigaste affärsregeln (K5) kan därför testas med vanliga jämförelser, utan att fånga stdout och utan att vänta tre sekunder per test. Av samma skäl ligger väntetiden i `Door.signal_seconds` och inte som en hårdkodad konstant. Testerna använder 0 sekunder.

**D4 – Spara efter varje ändring, via temporär fil.** Om registret bara sparades vid avslut skulle alla ändringar försvinna om terminalen stängdes med krysset eller Ctrl+C. Att skriva direkt till `cards.txt` med `fopen(..., "w")` tömmer filen innan den nya datan är skriven. Därför skrivs först `cards.txt.tmp`, och den ersätter originalet först när allt har lyckats.

---

## 4. Bygg och körning

| Verktyg | Version som använts | Krav |
|---------|---------------------|------|
| C-standard | C11 utan tillägg (`CMAKE_C_EXTENSIONS OFF`) | C11 |
| Kompilator | GCC 16.1.0 (MSYS2 MinGW-w64) | Valfri C11-kompilator: GCC, Clang eller MSVC |
| Byggsystem | CMake 4.4.3 med MinGW Makefiles | CMake ≥ 3.16 |
| Operativsystem | Windows 11 (10.0.26300) | – |
| IDE | CLion | Valfri |

**Från en ren utcheckning:**

```bash
git clone https://github.com/Andrija97/Passagesystem.git passagesystem
cd passagesystem
cmake -S . -B build                 # Windows/MinGW: lägg till -G "MinGW Makefiles"
cmake --build build
ctest --test-dir build --output-on-failure
./build/passagesystem               # Windows: .\build\passagesystem.exe
```

Bygget har kontrollerats från en ren kopia av källkoden i både Debug- och Release-läge (`-DCMAKE_BUILD_TYPE=Release`) med `-DPASSAGE_WERROR=ON`, utan varningar och med alla tester godkända.

Programmet tar en valfri sökväg till datafilen som argument (standard är `cards.txt` i arbetskatalogen). Det finns inga externa beroenden utöver standardbiblioteket. På Windows används dessutom `windows.h` (`SetConsoleOutputCP`, `Sleep`, `MoveFileExA`).

**Kända plattformsbegränsningar:**
- Programmet är byggt och testat **endast på Windows** med MinGW. Koden för POSIX (`nanosleep`, `rename`) har inte körts.
- Svenska tecken kräver en terminal med UTF-8. På Windows ställs det in automatiskt.
- Relativa sökvägar utgår från arbetskatalogen. I CLion är den `cmake-build-debug/` (se F9).

---

## 5. Testmetod och testresultat

### 5.1 Metod

Testningen gjordes på två nivåer:

1. **Manuella tester** varje arbetsdag. Indata, förväntat och faktiskt resultat fördes in i utvecklingsdagboken (`docs/dagbok.md`). Från dag 9 kördes många av dem med förberedd indata via omdirigering (`passagesystem.exe < indata.txt`), vilket blev möjligt först när EOF-felet F8 var åtgärdat.
2. **Automatiska tester** från dag 12 (`tests/`, körs med `ctest`). Ett eget minimalt testramverk (`CHECK`-makro och `struct TestStats`) utan externa beroenden. Fem testsviter, 123 kontroller:

| Svit | Kontroller | Täcker |
|------|-----------:|--------|
| `card_list` | 39 | Validering av kortnummer på gränserna, tillväxt med `realloc`, sökning, felvägar vid tillväxt (F6, F14) |
| `storage` | 27 | Spara och läsa tillbaka, felaktiga rader, dubbletter, CRLF, BOM, fil utan giltiga rader, säkerhetskopia |
| `access` | 23 | Beslut vid skanning, ändrad behörighet, dörrens tillstånd efter skanning |
| `door` | 8 | Signaltid 3 s, lampa släckt och dörr låst efter signal |
| `input` | 26 | Kortnummer på 4/16/17 tecken, för långa rader, felaktiga menyval, j/n, EOF |

Testfallen valdes med **ekvivalensklasser och gränsvärden**. För kortnummer betyder det 3 tecken (för kort), 4 (minsta), 16 (största) och 17 (för långt), samt klasserna "bara siffror", "innehåller bokstäver" och "innehåller å/ä/ö". Att gränsvärdet 16 först saknades ledde till F13 (se 5.3).

### 5.2 Testfall

| ID | Krav | Typ | Testdata och genomförande | Förväntat resultat | Faktiskt resultat | Bedömning |
|----|------|-----|---------------------------|--------------------|-------------------|-----------|
| T1 | K1 | Normal | Menyval 1 | `[LAMPA: GRÖN]` direkt, `[LAMPA: SLÄCKT]` efter 3 s | Som förväntat i PowerShell. I CLion syntes grönt först efter 3 s | Avvikelse → F4, åtgärdad dag 7. Godkänt efter åtgärd |
| T2 | K2, K3 | Normal | Lägg till `0042` (j) och `1111` (n), lista | Båda listas, `0042` med inledande nollor, rätt behörighet och dagens datum | Som förväntat | Godkänt |
| T3 | K3 | Gräns | Lägg till `123`, `0042`, `1234567890123456`, `12345678901234567` | 3 och 17 siffror avvisas, 4 och 16 godkänns | 16 siffror avvisades som "för långt" | Avvikelse → F13, åtgärdad dag 12. Godkänt efter åtgärd |
| T4 | K3 | Felaktig | Lägg till `0042` två gånger | Andra försöket avvisas | Kortet registrerades två gånger | Avvikelse → F3, åtgärdad dag 4. Godkänt efter åtgärd |
| T5 | K4 | Normal | Ändra `1111` till `j`, skanna, ändra till `n`, skanna | Grön efter första ändringen, röd efter andra. Kortet finns kvar | Som förväntat | Godkänt |
| T6 | K5 | Normal + felaktig | Skanna `0042` (behörig), `1111` (ej behörig), `9999` (okänt) och `42` | Grön, röd, röd + "OKÄNT KORT", röd + "OKÄNT KORT" | Som förväntat | Godkänt |
| T7 | Q1 | Felaktig | Menyn: `a`, `99`, `3abc`, tom rad | Felmeddelande och ny fråga för varje rad, ingen loop | Oändlig loop på `a` | Avvikelse → F1, åtgärdad dag 3. Godkänt efter åtgärd |
| T8 | Q1 | Felaktig | Kortnummer med 20 siffror följt av `0042` | Det långa numret avvisas, `0042` registreras normalt | Kortet `1234567890123456` registrerades och `7890` lästes som j/n-svar | Avvikelse → F7, åtgärdad dag 9. Godkänt efter åtgärd |
| T9 | Q1, K6 | Gräns | `echo 2 \| passagesystem.exe` (stdin tar slut) | Listar, "Inmatningen tog slut.", exit 0 | Oändlig loop, 16 MB utdata på 1,5 s | Avvikelse → F8, åtgärdad dag 9. Godkänt efter åtgärd |
| T10 | K7 | Normal | Lägg till två kort, avsluta, starta igen | "2 kort inlästa", samma data | Andra sparningen misslyckades på Windows | Avvikelse → F11, åtgärdad dag 11. Godkänt efter åtgärd |
| T11 | K7 | Felaktig | Fil med 12 rader: 2 giltiga, 9 felaktiga (ogiltigt nummer, dubblett, behörighet `7`, ogiltigt datum, för få/många fält, för lång rad), 1 tom | 2 kort inlästa, 9 varningar med radnummer och orsak, `.bak` skapas | Före dag 11 lästes allt in utan varning. Efter dag 11 avvisades även rad 1 felaktigt | Avvikelse → F10, F12, åtgärdade dag 11. Godkänt efter åtgärd |
| T12 | K7 | Felaktig | Starta med en fil som bara innehåller text, och med en katalog som sökväg | Tydligt fel, exit 1, filen orörd | Som förväntat | Godkänt |
| T13 | Q2 | Gräns | (Automatiskt) `card_list_add` när listan inte kan växa, med kapacitet nära `SIZE_MAX` | `false`, `items` och `capacity` oförändrade | Det första testet gick igenom av en slump. Kodgranskning visade heltalsöverspill | Avvikelse → F14, åtgärdad dag 13. Godkänt efter åtgärd |
| T14 | Q4 | – | `cmake -DPASSAGE_WERROR=ON` och bygge | Inga varningar | Med `-Wextra` gav dag 7-koden 2 varningar | Avvikelse → F5, åtgärdad dag 8. Godkänt efter åtgärd |

Alla testfall går igenom i den slutliga versionen. T3–T9, T11 och T13 körs också automatiskt, så att en ändring som återinför felet upptäcks direkt.

### 5.3 Fallstudie: F13 – kortnummer med exakt 16 siffror avvisades

**Upptäckt.** Det första automatiska testet av `read_line` (dag 12) gav `88 kontroller, 2 fel`:

```text
FEL tests/test_input.c:26: read_line("", number, sizeof number) == INPUT_OK
FEL tests/test_input.c:27: strcmp(number, "1234567890123456") == 0
```

**Reproduktion.** I programmet: menyval 3 och kortnumret `1234567890123456`. Programmet svarade `För långt kortnummer. Ange högst 16 siffror.`, alltså ett meddelande som säger emot sig självt.

**Undersökning.** Bufferten för kortnummer är `CARD_NUMBER_MAX_LEN + 1` = 17 byte. `fgets` läser då högst 16 tecken plus `'\0'`. Med exakt 16 siffror fylls bufferten, och radbrytningen ligger kvar i stdin. Åtgärden för F7 (dag 9) tolkade "ingen radbrytning i bufferten" som "raden är för lång". Det stämmer för 17 tecken och fler, men inte för exakt 16. Felet var alltså en **regression som infördes av åtgärden för ett annat fel**. Det syntes inte vid den manuella testningen dag 9, eftersom bara 4 och 20 siffror provades, alltså klart innanför och klart utanför gränsen.

**Åtgärd.** Två alternativ övervägdes: (1) göra alla buffertar en byte större, eller (2) låta `read_line` titta på nästa tecken. Alternativ 1 flyttar ansvaret till varje anropare, och felet kommer tillbaka nästa gång någon skriver `+ 1`. Alternativ 2 valdes, eftersom det åtgärdar felet på ett ställe:

```c
int next = getchar();
if (next == '\n' || next == EOF) {
    return INPUT_OK;            /* raden fyllde bufferten exakt */
}
discard_rest_of_line();         /* annars: verkligen för lång (F7) */
return INPUT_TOO_LONG;
```

**Kontroll.** `TOTALT: 88 kontroller, 0 fel - OK`. I programmet registreras ett 16-siffrigt kort, och 17 siffror ger fortfarande felmeddelandet. Testet ligger kvar och skyddar mot att felet kommer tillbaka.

### 5.4 Analys av testresultaten

Av de 14 felen hittades 10 vid manuell testning, 2 vid kodgranskning (F6, F14), 1 av kompilatorn efter att `-Wextra` slagits på (F5) och 1 av de automatiska testerna (F13). Felen kan grupperas efter var de uppstod:

| Kategori | Fel | Antal |
|----------|-----|------:|
| Inmatning från stdin | F1, F7, F8, F13 | 4 |
| Filhantering | F9, F10, F11, F12 | 4 |
| Terminal och plattform | F2, F4 | 2 |
| Minneshantering | F6, F14 | 2 |
| Affärslogik | F3 | 1 |
| Byggkonfiguration | F5 | 1 |

**Slutsatser:**

1. **Nästan alla fel låg i gränssnittet mot omgivningen**, inte i kärnlogiken. Bara F3 var ett rent logikfel. Inmatning och filer svarar för 8 av 14 fel. De delar av koden som tar emot data utifrån behöver alltså mest testning, och det var också där de automatiska testerna lades först.
2. **Fyra fel syntes bara i en viss miljö**: F4 (CLion i stället för PowerShell), F9 (arbetskatalogen), F11 (Windows `rename`) och F12 (filer från Notepad). Att testa på ett enda sätt räcker inte. Det talar för att köra testerna även på Linux (se 7.5).
3. **Två fel var regressioner eller följdfel**: F13 infördes av åtgärden för F7, och F12 blev synligt genom den strängare valideringen för F10. Det motiverar automatiska tester som körs efter *varje* ändring, inte bara manuell testning av det som just ändrats.
4. **Gränsvärden måste testas exakt på gränsen.** Både F13 (16 siffror) och F14 (kapaciteten där multiplikationen slår runt) missades av tester som låg nära gränsen men inte på den.

---

## 6. Spårbarhet

| Krav | Implementation | Testfall | Resultat |
|------|----------------|----------|----------|
| K1 Öppna dörren på distans, grön 3 s | `door_open_remote`, `door_signal` (`door.c`), `DOOR_SIGNAL_SECONDS` | T1, `test_door` | Godkänt (efter F4) |
| K2 Lista alla kort | `card_list_print` (`card_list.c`) | T2 | Godkänt |
| K3 Lägg till kort, text, inga dubbletter | `cmd_add_card` (`menu.c`), `card_number_is_valid`, `card_list_find`, `card_list_add` | T2, T3, T4, `test_number_validation` | Godkänt (efter F3, F13) |
| K4 Ändra behörighet utan att ta bort | `cmd_change_access` (`menu.c`) | T5, `test_access_after_change` | Godkänt |
| K5 Kortskanning grön/röd/okänt | `access_check`, `access_scan` (`access.c`) | T6, `test_access_decisions`, `test_access_scan_door` | Godkänt |
| K6 Avsluta kontrollerat | `menu_run` (`MENU_QUIT`, EOF), `card_list_free` (`main.c`) | T9 | Godkänt (efter F8) |
| K7 Fillagring och felhantering | `storage_load`, `parse_card_line`, `storage_save`, `replace_file`, `storage_backup` (`storage.c`) | T10, T11, T12, `test_storage` | Godkänt (efter F9–F12) |
| Q1 Robust inmatning | `read_line`, `read_int`, `read_yes_no` (`input.c`) | T7, T8, T9, `test_input` | Godkänt (efter F1, F7, F8, F13) |
| Q2 Minnessäkerhet | `ensure_capacity` (`card_list.c`) | T13, `test_grow_failure_keeps_list`, `test_grow_size_overflow` | Godkänt (efter F6, F14) |
| Q3 Inga globala variabler | `AccessSystem` (`access.h`) skapas i `main` | Kodgranskning | Godkänt |
| Q4 Varningsfritt bygge | `passage_warnings()` (`CMakeLists.txt`), `PASSAGE_WERROR` | T14 | Godkänt (efter F5) |
| Q5 Tydligt ansvar per modul | Modulerna i avsnitt 3.1, `passage_core` | Refaktorering dag 13, test per modul | Godkänt |

**Felen F1–F14 kopplade till krav och commit:**

| Fel | Krav | Hittat | Åtgärdat | Commit |
|-----|------|--------|----------|--------|
| F1 Oändlig loop vid bokstav i menyn | Q1 | Dag 2, manuellt | Dag 3 | `fix(F1): ersätt scanf i menyn med read_int` |
| F2 Å/ä/ö fel i Windows-terminalen | – | Dag 2, manuellt | Dag 3 | `fix(F2): sätt UTF-8 som teckentabell i Windows-konsolen` |
| F3 Dubbletter kunde registreras | K3 | Dag 4, manuellt | Dag 4 | `fix(F3): förhindra dubbletter med card_list_find` |
| F4 Grön lampa syntes för sent i CLion | K1 | Dag 6, manuellt | Dag 7 | `fix(F4): flusha stdout innan dörren väntar` |
| F5 Varning signed/unsigned | Q4 | Dag 8, kompilator | Dag 8 | `fix(F5): använd size_t som loopindex` |
| F6 Minnesläcka om `realloc` misslyckas | Q2 | Dag 8, granskning | Dag 8 | `fix(F6): spara realloc-resultat i temporär pekare` |
| F7 För lång inmatning läckte in i nästa fråga | Q1 | Dag 3, manuellt | Dag 9 | `fix(F7): kasta resten av för långa rader i read_line` |
| F8 Oändlig loop vid EOF | Q1, K6 | Dag 9, manuellt | Dag 9 | `fix(F8): avsluta kontrollerat vid EOF i stället för att loopa` |
| F9 Registret "försvann" (arbetskatalog) | K7 | Dag 10, manuellt | Dag 10 | `fix(F9): visa vilken fil som används och ta sökväg som argument` |
| F10 Felaktigt filinnehåll lästes in | K7 | Dag 10, manuellt | Dag 11 | `fix(F10): validera varje rad i datafilen och avvisa dubbletter` |
| F11 Andra sparningen misslyckades på Windows | K7 | Dag 11, manuellt | Dag 11 | `fix(F11): ersätt befintlig fil med MoveFileExA på Windows` |
| F12 Första raden avvisades vid BOM | K7 | Dag 11, manuellt | Dag 11 | `fix(F12): hoppa över UTF-8 BOM i början av datafilen` |
| F13 16 siffror avvisades | K3, Q1 | Dag 12, automatiskt test | Dag 12 | `fix(F13): godkänn rad som fyller bufferten exakt i read_line` |
| F14 Heltalsöverspill före `realloc` | Q2 | Dag 13, granskning | Dag 13 | `fix(F14): förhindra heltalsöverspill i ensure_capacity` |

---

## 7. Arbetssätt och reflektion

### 7.1 Planering och delmål

Arbetet planerades i 15 arbetsdagar med ett tydligt delmål per dag. Varje dag avslutades med ett program som gick att bygga och köra:

| Dagar | Delmål |
|-------|--------|
| 1–2 | Projektstruktur, meny, datamodell och dynamisk array |
| 3–5 | Säker inmatning, validering, dubbletter och behörighet |
| 6–7 | Dörr, lampa och kortskanning, **alla funktionella krav klara** |
| 8–9 | Kvalitet: strängare varningar, minnessäkerhet och robust inmatning |
| 10–11 | Fillagring och validering av filinnehåll (VG) |
| 12–13 | Automatiska tester och refaktorering |
| 14–15 | Teknisk rapport, slutlig README och release |

Ordningen valdes så att alla funktionella krav var klara efter en knapp halvtid. Resten av tiden kunde då läggas på kvalitet och VG-kraven, utan risk att något krav saknades vid inlämningen.

### 7.2 Spårbarhet i Git och dagbok

Varje fel fick ett ID (F1–F14) som används på tre ställen: i dagboken (reproduktion, undersökning, åtgärd, kontroll), i felavsnittet i README och i commit-meddelandet (`fix(F7): ...`). Det går därför att följa ett fel från upptäckt till ändrad kodrad, t.ex. med `git log --grep="F11" -p`, som visar commiten och exakt vilka rader som ändrades. Commit-meddelandena följer formatet `typ: beskrivning` (`feat`, `fix`, `refactor`, `test`, `build`, `docs`), så att historiken visar vad som är ny funktion och vad som är rättning. Dagboken fungerade som en enkel backlog: observationer som inte åtgärdades direkt fördes in under "Nästa steg" eller "Observation" och togs upp en senare dag (t.ex. F7, som observerades dag 3 och åtgärdades dag 9).

### 7.3 Vad som fungerade väl

- **Felnumreringen.** Att skriva ner reproduktion, orsak och kontroll för varje fel tog tid, men det gjorde rapporten möjlig att skriva och tvingade fram en verklig förståelse av felen i stället för gissningar.
- **Tidiga designval som gav utdelning senare.** Att väntetiden lades i `Door.signal_seconds` (dag 6) gjorde att dörren kunde testas utan väntan dag 13. Kortnummer som text (dag 2) gjorde att `"42"` och `"0042"` aldrig blandades ihop.
- **Funktionella krav först.** Alla krav var klara dag 7, så det fanns aldrig någon stress över att inte bli färdig.

### 7.4 Vad som tog längre tid än väntat

- **Inmatning.** Fyra fel (F1, F7, F8, F13) gällde samma problem: data som ligger kvar i eller tar slut på stdin. Det som verkade vara en enkel `scanf` dag 1 blev det mest omarbetade området i hela programmet.
- **Filhantering.** Själva sparningen tog en dag, men valideringen och plattformsskillnaderna (F10–F12) tog lika lång tid till.

### 7.5 Vad jag skulle göra annorlunda

1. **Slå på `-Wextra` och `-Wpedantic` från dag 1.** F5 hade då aldrig uppstått.
2. **Skriva automatiska tester tidigare**, helst samtidigt med `input.c` på dag 3. F13 hade då upptäckts dag 9 i stället för dag 12, och F8 hade blivit tydligt direkt, eftersom ett test som matar stdin från en fil kräver korrekt hantering av EOF.
3. **Testa på mer än en plattform.** Fyra fel var miljöberoende. En kontinuerlig byggtjänst (t.ex. GitHub Actions) som bygger och kör testerna på både Windows och Linux vid varje push hade gett större säkerhet.
4. **Bestämma filformatet med en rubrikrad från början**, t.ex. `# passagesystem v1`. Då hade programmet direkt kunnat avgöra om det fått fel fil.

### 7.6 Agilt arbetssätt

Arbetet var iterativt: varje dag gav en körbar version (en *inkrement*), och testresultaten från en dag styrde vad som gjordes nästa dag. Dagboken fungerade som både sprintlogg och backlog. Ett mer renodlat agilt arbetssätt hade kunnat innebära att kraven formulerades som användarberättelser med acceptanskriterier redan från start. Testfallen T1–T14 är i praktiken sådana acceptanskriterier, men de skrevs i efterhand. Med korta sprintar om tre dagar och en genomgång efter varje sprint hade problemområdet "inmatning" troligen upptäckts som en risk tidigare och fått en samlad lösning i stället för fyra separata rättningar.

### 7.7 Prioriterade kvarvarande förbättringar

| Prio | Förbättring | Motivering |
|-----:|-------------|------------|
| 1 | Bygga och köra testerna på Linux, t.ex. med GitHub Actions | POSIX-koden (`nanosleep`, `rename`) har aldrig körts. Fyra av fjorton fel var miljöberoende, så risken för fel här är störst |
| 2 | Rubrikrad med version i datafilen | Gör det möjligt att känna igen fel fil och att ändra formatet senare utan att gamla filer tolkas fel (observation dag 11) |
| 3 | Testa minnesfel med en ersättare för `malloc` (t.ex. CMocka) | Felvägen när `card_list_init` misslyckas testas inte i dag. Testerna för `realloc` bygger på att kapaciteten manipuleras |
| 4 | Kontrollera att datum är verkliga (t.ex. avvisa `2026-02-31`) | Liten risk, eftersom datum bara skapas av programmet, men handredigerade filer kan innehålla omöjliga datum |
| 5 | Möjlighet att ta bort kort | Inget krav, men ett naturligt nästa steg för användaren |
