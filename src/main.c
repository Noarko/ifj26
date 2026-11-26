/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: main.c
 * Popis: Vstupní bod překladače: čte IFJ26 ze stdin, píše IFJcode26 na stdout.
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 * AI (Codex), prompt: "Zapoj sémantiku a generátor IFJcode26 do main."
 */

#include <stdio.h>

#include "ast.h"
#include "codegen.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h"

/**
 * Entry point. Reads the source program from stdin, prints IFJcode26 to
 * stdout and returns 0 or the corresponding error code.
 */
int main(void) {
  Scanner scanner;
  ErrorCode error = scanner_init(&scanner, stdin);
  if (error != ERR_OK) {
    return error;
  }

  AstProgram program = {0};
  error = parser_parse(scanner_next, &scanner, &program);
  if (error == ERR_OK) {
    error = SEMANTIC_analysis(&program);
  }
  if (error == ERR_OK) {
    CodeGen generator;
    cg_init(&generator, stdout);
    cg_program(&generator, &program);
  }

  ast_program_free(&program);
  scanner_destroy(&scanner);
  return error;
}
