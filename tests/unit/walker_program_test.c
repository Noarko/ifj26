/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: walker_program_test.c
 * Popis: Preloží program zo stdin cez scanner, parser a AST walker a vypíše
 *        IFJcode26 na stdout. Slúži na testovanie, kým nie je hotový main.c.
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napísaný s Claude, prompt: "test celeho programu cez walker"
 */

#include <stdio.h>

#include "codegen.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h" // AI (Codex)

int main(void) {
  Scanner scanner;
  scanner_init(&scanner, stdin);
  AstProgram program = {0};
  ErrorCode error = parser_parse(scanner_next, &scanner, &program);
  // AI (Codex), prompt: "Nech sémantiku doplnit cíle volání pro walker."
  if (error == ERR_OK) {                 // AI (Codex)
    error = SEMANTIC_analysis(&program); // AI (Codex)
  } // AI (Codex)
  if (error == ERR_OK) {
    CodeGen cg;
    cg_init(&cg, stdout);
    cg_program(&cg, &program);
  }
  ast_program_free(&program);
  scanner_destroy(&scanner);
  return error;
}