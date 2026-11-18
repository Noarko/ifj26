# Testy scannera a parsera

Každý test je dvojica `nazov.ifj` (vstupný program) a `nazov.rc` (očakávaný návratový kód prekladača).

| Predpona | Význam |
|---|---|
| `ok_` | platný program, očakávaný kód 0 |
| `err1_` | lexikálna chyba (spec 1.1) |
| `err2_` | syntaktická chyba (spec 1.2, sekcia 3) |
| `unsure_` | špecifikácia neurčuje, či ide o chybu 1 alebo 2; `.rc` zodpovedá súčasnej implementácii, treba overiť na fóre |

Spustenie (prekladač číta zo stdin):

    tests/syntax/run.sh ./ifj26

Testy `ok_` overujú len to, že prekladač program prijme; výstup interpretácie sa tu nekontroluje.

Testy vytvorené s pomocou AI (Claude), prompt: "daj mi testy na ktorych si to testoval".
