# Utvecklingsdagbok – Passagesystem

Dagboken beskriver vad som gjordes varje arbetsdag, vilka fel som hittades och hur de löstes. Felen numreras **F1, F2, ...** så att de kan refereras i den tekniska rapporten.

------

# Dag 1 – Projektstart och huvudmeny

**Mål:** Sätta upp projektet så att det går att bygga och köra en tom meny.


**Gjort:**
- Läste igenom kraven och delade upp arbetet i delmål (meny → datamodell → inmatning → funktioner → filhantering → test → dokumentation).
- Skapade `CMakeLists.txt` med C11 och `-Wall`.
- Skapade `.gitignore` så att `build/` och binärer inte hamnar i repot.
- Skrev `main.c` med en `while`-loop som visar menyn och tar emot ett val med `switch`.

**Designval:** Menyn körs i en `while`-loop med flaggan `running` i stället för att `main` anropar sig själv rekursivt. Det kräver uppgiften, och dessutom kan stacken aldrig växa hur långt som helst.

**Problem/fel:** Inga kända ännu. Jag har bara testat att mata in giltiga siffror.

**Nästa steg:** Datamodell för kort (`struct`) och en dynamisk array.
