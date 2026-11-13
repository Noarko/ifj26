/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: conv_test.c
 * Popis: Unit test vestavěných funkcí toStr, toInt, strLength a chr.
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napsán s Claude, prompt: "test konverzií – toStr pre Int, Double
 * a Unit, toInt so zápornym číslom, strLength s novým riadkom, chr"
 */

#include <stdio.h>

#include "codegen.h"

/** Vypíše hodnotu z vrcholu zásobníku a nový řádek. */
static void print_line(CodeGen *cg) {
  cg_print(cg);
  printf("WRITE string@\\010\n");
}

/** Očekávaný výstup: 42, 2.50, -3, 6, A, () */
int main(void) {
  CodeGen cg;
  cg_init(&cg, stdout);
  cg_program_start(&cg, "runFoo");
  cg_function_start(&cg, "runFoo");

  cg_push_int(&cg, 42); // toStr(42) -> "42"
  cg_to_str_int(&cg);
  print_line(&cg);

  cg_push_float(&cg, 2.5); // toStr(2.5) -> "2.50"
  cg_to_str_float(&cg);
  print_line(&cg);

  cg_push_float(&cg, -3.5); // toInt(-3.5) -> -3 (oseknutie)
  cg_to_int(&cg);
  print_line(&cg);

  cg_push_string(&cg, "hello\n"); // strLength("hello\n") -> 6
  cg_str_length(&cg);
  print_line(&cg);

  cg_push_int(&cg, 65); // chr(65) -> "A"
  cg_char(&cg);
  print_line(&cg);

  cg_push_nil(&cg); // toStr(()) -> "()"
  cg_to_str_unit(&cg);
  print_line(&cg);

  cg_push_nil(&cg);
  cg_function_end(&cg);
  cg_program_end(&cg);
  return 0;
}