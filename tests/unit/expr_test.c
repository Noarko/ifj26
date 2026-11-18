/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: expr_test.c
 * Popis: Unit test generování operátorů (aritmetika, konverze, konkatenace,
 *        relační operátory, unární mínus).
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napsán s Claude, prompt: "test operátorov generátora – každý výraz
 * vyhodnotiť na zásobníku a vypísať výsledok"
 */

#include <stdio.h>

#include "codegen.h"

/** Vybere výsledek výrazu ze zásobníku do r a vypíše ho s novým řádkem. */
static void print_result(CodeGen *cg) {
  cg_pop_variable(cg, "r", 1);
  printf("WRITE ");
  cg_variable(cg, "r", 1);
  printf("\nWRITE string@\\010\n");
}

/** Vygeneruje program, který vypíše výsledky několika výrazů. */
int main(void) {
  CodeGen cg;
  cg_init(&cg, stdout);
  cg_program_start(&cg, "runFoo");
  cg_function_start(&cg, "runFoo");
  cg_define_variable(&cg, "r", 1);

  // 6 * 7 + 1  -> 43
  cg_push_int(&cg, 6);
  cg_push_int(&cg, 7);
  cg_mul(&cg);
  cg_push_int(&cg, 1);
  cg_add(&cg);
  print_result(&cg);

  // 7 / 2  (Int / Int) -> 3
  cg_push_int(&cg, 7);
  cg_push_int(&cg, 2);
  cg_div_int(&cg);
  print_result(&cg);

  // -7 / 2  -> -3 (zaokrúhľuje k nule)
  cg_push_int(&cg, 7);
  cg_negate_int(&cg);
  cg_push_int(&cg, 2);
  cg_div_int(&cg);
  print_result(&cg);

  // 7 / 2.0  (Int -> Double) -> 3.5 = 0x1.cp+1
  cg_push_int(&cg, 7);
  cg_int_to_float(&cg);
  cg_push_float(&cg, 2.0);
  cg_div_float(&cg);
  print_result(&cg);

  // "IFJ" + "26" -> IFJ26
  cg_push_string(&cg, "IFJ");
  cg_push_string(&cg, "26");
  cg_concat(&cg);
  print_result(&cg);

  // 3 < 5 -> true
  cg_push_int(&cg, 3);
  cg_push_int(&cg, 5);
  cg_less(&cg);
  print_result(&cg);

  // 3 <= 3 -> true
  cg_push_int(&cg, 3);
  cg_push_int(&cg, 3);
  cg_less_equal(&cg);
  print_result(&cg);

  // 5 >= 6 -> false
  cg_push_int(&cg, 5);
  cg_push_int(&cg, 6);
  cg_more_equal(&cg);
  print_result(&cg);

  // 4 != 4 -> false
  cg_push_int(&cg, 4);
  cg_push_int(&cg, 4);
  cg_not_equal(&cg);
  print_result(&cg);

  // "abc" < "abd" -> true (lexikograficky)
  cg_push_string(&cg, "abc");
  cg_push_string(&cg, "abd");
  cg_less(&cg);
  print_result(&cg);

  // 2 == 2.0 (Int -> Double) -> true
  cg_push_int(&cg, 2);
  cg_int_to_float(&cg);
  cg_push_float(&cg, 2.0);
  cg_equal(&cg);
  print_result(&cg);

  // -(2.5) -> -0x1.4p+1
  cg_push_float(&cg, 2.5);
  cg_negate_float(&cg);
  print_result(&cg);

  cg_push_nil(&cg);
  cg_function_end(&cg);
  cg_program_end(&cg);
  return 0;
}