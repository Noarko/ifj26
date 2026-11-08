/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: codegen.c
 * Popis: Generátor cílového kódu IFJcode26.
 * Autoři: Andrej Cakó (xcakoan00)
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "codegen.h"

// Implementácia codegen.h
void cg_string(FILE *out, const char *str) {
  fputs("string@", out);

  for (const char *const_c = str; *const_c != '\0'; const_c++) {
    unsigned char c = (unsigned char)*const_c;

    if (c <= 32 || c == '#' || c == '\\') {
      fprintf(out, "\\%03d", c);
    } else
      fputc(c, out);
  }
}

void cg_int(FILE *out, long long value) { fprintf(out, "int@%lld", value); }

void cg_float(FILE *out, double value) { fprintf(out, "float@%a", value); }