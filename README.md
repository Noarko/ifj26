# IFJ26 – překladač (IFJ/IAL 2026/27, varianta vv-BVS)

Překladač jazyka IFJ26 do IFJcode26 v C. Čte ze `stdin`, píše na `stdout`, chyby na `stderr`.

## Rychlý start
```sh
make              # překlad (výchozí cíl, ten spouští hodnotitelé)
make build-check  # formátování + statická analýza + překlad (používejte při vývoji)
make test         # end-to-end testy z tests/
make test-frontend # testy lexeru, parseru a sémantiky bez interpretu
make debug        # překlad s AddressSanitizer/UBSan
make format       # přeformátuje kód (clang-format, styl LLVM)
```
Ruční spuštění:
```sh
./ifj26 < tests/basic/factorial.ifj > out.code
./tools/ic26int-linux-x86_64 out.code < tests/basic/factorial.in
```
Referenční chování ve Scale: `scala run tools/ifj26.scala program.scala`.

## Moduly a vlastníci
| Modul | Soubory | Vlastník |
|---|---|---|
| Lexikální analýza (KA) | `scanner.c/h` | člen 1 |
| Precedenční SA výrazů | `expr.c/h` | člen 1 |
| Rekurzivní sestup | `parser.c/h` | člen 2 |
| AST | `ast.c/h` | člen 2 |
| Tabulka symbolů (AVL) | `symtable.c/h` | člen 3 |
| Sémantické kontroly | `semantic.c/h` | člen 3 |
| Generátor IFJcode26 | `codegen.c/h` | člen 4 |
| Návratové kódy | `error.h` | společné |

Rozšíření (vlastník ho dotáhne přes všechny vrstvy): FUNEXP, INTERPOLATEDS – člen 1;
BOOLTHEN, PARAMLISTS – člen 2; VALMEM, EXTKW (+ rezerva ALGEBDT) – člen 3; CONTROL – člen 4.

## Pravidla práce s gitem (povinné dle zadání)
- **Nikdy necommitovat přímo do `main`.** Větev na každou úlohu: `feat/scanner-strings`, `fix/parser-else`.
- Malé commity, jeden commit = jedna věc, po každém commitu musí jít kód přeložit.
- Zprávy commitů podle Conventional Commits: `feat(scanner): support nested block comments`.
- Pull request → **review od člena z jiného modulu** → zelené CI → merge.
- Před commitem `make format`.

## Testy
Do `tests/<kategorie>/` přidejte `jmeno.ifj` a podle potřeby `jmeno.in`, `jmeno.out`
(očekávaný výstup), `jmeno.rc` (očekávaný kód překladače, výchozí 0),
`jmeno.irc` (očekávaný kód interpretu, např. 40). Filtr: `tests/run_tests.sh errors/`.

## Odevzdání
`make pack` vytvoří ZIP (upravte jméno v Makefile na login vedoucího), pak
`tools/is_it_ok.sh xlogin00.zip`. Do archivu nepatří `tools/`, `.github/` ani `tests/` (tests jsou nepovinné).
Soubory `rozdeleni` a `rozsireni` musí končit LF.

## Hlavičky souborů
Každý zdrojový soubor začíná názvem projektu a jmény + loginy autorů, kteří na něm skutečně
pracovali. Každá funkce má komentář s popisem rozhraní. Kód vytvořený AI označte komentářem
včetně promptu.
