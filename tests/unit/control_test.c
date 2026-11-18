/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: control_test.c
 * Popis: Unit test generování if-else a while (vnořený if v cyklu).
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napsán s Claude, prompt: "test while s vnoreným if-else,
 * overenie unikátnych návestí a skokov v ic26int"
 */

#include <stdio.h>

#include "codegen.h"

/**
 * Vygeneruje program:
 *   var i = 3
 *   while i > 0 do
 *     if i == 2 then print("dva") else print(i)
 *     i = i - 1
 *   print("\n")
 * Interpret musí vypsat "3dva1".
 */
int main(void) {
  CodeGen cg;
  cg_init(&cg, stdout);
  cg_program_start(&cg, "runFoo");
  cg_function_start(&cg, "runFoo");
  cg_define_variable(&cg, "i", 1);

  // var i = 3
  cg_push_int(&cg, 3);
  cg_pop_variable(&cg, "i", 1);

  // while i > 0 do
  int w = cg_while_start(&cg);
  cg_push_variable(&cg, "i", 1);
  cg_push_int(&cg, 0);
  cg_more(&cg);
  cg_while_condition(&cg, w);

  //   if i == 2 then
  cg_push_variable(&cg, "i", 1);
  cg_push_int(&cg, 2);
  cg_equal(&cg);
  int f = cg_if_start(&cg);
  printf("WRITE string@dva\n"); //     print("dva")
  cg_if_else(&cg, f);
  printf("WRITE "); //   else print(i)
  cg_variable(&cg, "i", 1);
  printf("\n");
  cg_if_end(&cg, f);

  //   i = i - 1
  cg_push_variable(&cg, "i", 1);
  cg_push_int(&cg, 1);
  cg_sub(&cg);
  cg_pop_variable(&cg, "i", 1);
  cg_while_end(&cg, w);

  // print("\n")
  printf("WRITE string@\\010\n");

  cg_push_nil(&cg);
  cg_function_end(&cg);
  cg_program_end(&cg);
  return 0;
}