/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: walker_control_test.c
 * Popis: Unit test AST walkera – if, while, prekrytie premennej, vstavané
 *        funkcie. AST vytvorí parser zo zdrojového textu.
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napísaný s Claude, prompt: "test pre if, while a volania funkcii"
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>

#include "codegen.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h" // AI (Codex)

static const char *SOURCE = "import ifj26.*\n"
                            "@main def runFoo() =\n" // AI (Codex)
                            "  val x = 10\n"
                            "  if x > 5 then\n"
                            "    val x = 20\n"
                            "    print(x)\n"
                            "  else\n"
                            "    print(\"mensie\")\n"
                            "  print(x)\n"
                            "  print(\"\\n\")\n"
                            "  var i = 3\n"
                            "  while i > 0 do\n"
                            "    print(i)\n"
                            "    i = i - 1\n"
                            "  print(\"\\n\")\n"
                            "  val s = toStr(42)\n"
                            "  print(s)\n"
                            "  val n = strLength(\"ahoj\")\n"
                            "  print(n)\n"
                            "  print(())\n";

int main(void) {
  FILE *in = fmemopen((void *)SOURCE, strlen(SOURCE), "r");
  Scanner scanner;
  scanner_init(&scanner, in);
  AstProgram program = {0};
  // AI (Codex), prompt: "Nech sémantiku doplnit cíle volání pro walker."
  if (parser_parse(scanner_next, &scanner, &program) != ERR_OK || // AI (Codex)
      SEMANTIC_analysis(&program) != ERR_OK) {                    // AI (Codex)
    fprintf(stderr, "analýza zlyhala\n");                         // AI (Codex)
    ast_program_free(&program);                                   // AI (Codex)
    scanner_destroy(&scanner);                                    // AI (Codex)
    fclose(in);                                                   // AI (Codex)
    return 1;
  }

  CodeGen cg;
  cg_init(&cg, stdout);
  cg_program_start(&cg, "runFoo");
  cg_function_start(&cg, "runFoo");
  cg_function_body(&cg, &program.functions->body);
  cg_push_nil(&cg);
  cg_function_end(&cg);
  cg_program_end(&cg);

  ast_program_free(&program);
  scanner_destroy(&scanner);
  fclose(in);
  return 0;
}