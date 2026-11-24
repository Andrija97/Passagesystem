# Passagesystem i C

Administrationsprogram för ett mindre passagesystem. Programmet körs i terminalen och simulerar kortläsare, dörr och statuslampa. Det behövs ingen fysisk kortläsare eller Arduino.

> **Status:** Under utveckling. Huvudmenyn finns men menyvalen är inte implementerade än.

## Funktioner (plan)

- [ ] Öppna dörren på distans (grön lampa i 3 sekunder)
- [ ] Lista samtliga kort
- [ ] Lägga till nytt kort (inga dubbletter)
- [ ] Ändra behörighet för ett kort
- [ ] Simulera kortskanning (grön/röd lampa)
- [x] Avsluta programmet kontrollerat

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
├── CMakeLists.txt   # Byggfil
├── src/
│   └── main.c       # Huvudprogram med meny
└── docs/
    └── dagbok.md    # Utvecklingsdagbok
```
