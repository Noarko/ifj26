/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: string_test.c
 * Popis: Unit test vestavěných funkcí ord a subStr.
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napsán s Claude, prompt: "test ord – index v rozsahu, za koncom,
 * záporný index, prázdny reťazec"
 */

#include <stdio.h>

#include "codegen.h"

/** Vypíše hodnotu z vrcholu zásobníku a nový řádek. */
static void print_line(CodeGen *cg) {
  cg_print(cg);
  printf("WRITE string@\\010\n");
}

/** Očekávaný výstup: 101, -1, -1, -1 */
int main(void) {
  CodeGen cg;
  cg_init(&cg, stdout);
  cg_program_start(&cg, "runFoo");
  cg_function_start(&cg, "runFoo");

  cg_push_string(&cg, "hello"); // ord("hello", 1) -> 'e' = 101
  cg_push_int(&cg, 1);
  cg_ord(&cg);
  print_line(&cg);

  cg_push_string(&cg, "hello"); // ord("hello", 5) -> za koncom -> -1
  cg_push_int(&cg, 5);
  cg_ord(&cg);
  print_line(&cg);

  cg_push_string(&cg, "hello"); // ord("hello", -1) -> záporný -> -1
  cg_push_int(&cg, -1);
  cg_ord(&cg);
  print_line(&cg);

  cg_push_string(&cg, ""); // ord("", 0) -> prázdny reťazec -> -1
  cg_push_int(&cg, 0);
  cg_ord(&cg);
  print_line(&cg);

  cg_push_string(&cg, "hello"); // subStr("hello", 1, 4) -> "ell"
  cg_push_int(&cg, 1);
  cg_push_int(&cg, 4);
  cg_substr(&cg);
  print_line(&cg);

  cg_push_string(&cg, "hello"); // subStr("hello", 2, 2) -> "" (prázdny)
  cg_push_int(&cg, 2);
  cg_push_int(&cg, 2);
  cg_substr(&cg);
  print_line(&cg);

  cg_push_string(&cg, "abc"); // subStr("abc", 2, 10) -> end > dĺžka -> chyba 40
  cg_push_int(&cg, 2);
  cg_push_int(&cg, 10);
  cg_substr(&cg);
  print_line(&cg); // sem sa program nedostane

  cg_push_nil(&cg);
  cg_function_end(&cg);
  cg_program_end(&cg);
  return 0;
}