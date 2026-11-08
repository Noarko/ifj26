/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: program_test.c
 * Popis: Unit test kostry programu (cg_program_start, cg_program_end).
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napsán s Claude, prompt: "test kostry programu – hlavná funkcia
 * s iným menom ako main, EXIT nesmie pustiť vykonávanie do ďalšej funkcie"
 */

#include <stdio.h>

#include "codegen.h"

/**
 * Vygeneruje program s hlavní funkcí "runFoo" a za ní další funkcí.
 * Interpret musí vypsat jen "program OK" a skončit s kódem 0.
 */
int main(void) {
  CodeGen cg;
  cg_init(&cg, stdout);

  cg_program_start(&cg, "runFoo");

  // hlavná funkcia (ručne, kým nebude hotový bod 4)
  printf("LABEL $runFoo\n");
  printf("CREATEFRAME\n");
  printf("PUSHFRAME\n");

  // dve premenné "x" v rôznych scopoch (ako v ukážke 03_scope)
  cg_define_variable(&cg, "x", 1);
  cg_define_variable(&cg, "x", 2);

  printf("MOVE ");
  cg_variable(&cg, "x", 1);
  printf(" int@10\n");

  printf("MOVE ");
  cg_variable(&cg, "x", 2);
  printf(" int@20\n");

  printf("WRITE ");
  cg_variable(&cg, "x", 2);
  printf("\nWRITE ");
  cg_variable(&cg, "x", 1);
  printf("\nWRITE string@\\032program\\032OK\\010\n");

  printf("POPFRAME\n");
  printf("RETURN\n");

  // ďalšia funkcia – sem sa vykonávanie nesmie dostať
  printf("LABEL $other\n");
  printf("WRITE string@CHYBA\\010\n");
  printf("RETURN\n");

  cg_program_end(&cg);
  return 0;
}