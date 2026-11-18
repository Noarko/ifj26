/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: walker_vars_test.c
 * Popis: Unit test AST walkera – premenné a priradenie. AST vytvorí parser.
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napísaný s Claude, prompt: "test pre premenne a rozsahy, AST nech
 * spravi parser zo zdrojaku"
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>

#include "codegen.h"
#include "parser.h"
#include "scanner.h"

static const char *SOURCE = "import ifj26.*\n"
                            "def runFoo() =\n"
                            "  val x = 10\n"
                            "  var y = x + 5\n"
                            "  y = y * 2\n"
                            "  var z = y - x\n";

int main(void) {
  FILE *in = fmemopen((void *)SOURCE, strlen(SOURCE), "r");
  Scanner scanner;
  scanner_init(&scanner, in);
  AstProgram program = {0};
  if (parser_parse(scanner_next, &scanner, &program) != ERR_OK) {
    fprintf(stderr, "parser zlyhal\n");
    return 1;
  }

  CodeGen cg;
  cg_init(&cg, stdout);
  cg_program_start(&cg, "runFoo");
  cg_function_start(&cg, "runFoo");
  cg_function_body(&cg, &program.functions->body);

  // výpis premenných: y = 30, z = 20
  printf("WRITE LF@y$1\nWRITE string@\\010\n");
  printf("WRITE LF@z$1\nWRITE string@\\010\n");

  cg_push_nil(&cg);
  cg_function_end(&cg);
  cg_program_end(&cg);

  ast_program_free(&program);
  scanner_destroy(&scanner);
  fclose(in);
  return 0;
}