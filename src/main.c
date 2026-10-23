/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: main.c
 * Popis: Vstupní bod překladače: čte IFJ26 ze stdin, píše IFJcode26 na stdout.
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include <stdio.h>

#include "codegen.h"
#include "error.h"
#include "parser.h"

/**
 * Entry point. Reads the source program from stdin, prints IFJcode26 to
 * stdout and returns 0 or the corresponding error code.
 */
int main(void) {
  // TODO: parse stdin -> AST, run semantic checks, generate code.
  printf(".IFJcode26\n");
  return ERR_OK;
}
