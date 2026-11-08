/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: function_test.c
 * Popis: Unit test začátku a konce funkce a předávání přes zásobník.
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napsán s Claude, prompt: "test funkcie add(a, b) volanej z main,
 * parametre a výsledok cez dátový zásobník podľa dema, slajd 51"
 */

#include <stdio.h>

#include "codegen.h"

/**
 * Vygeneruje program:  def add(a: Int, b: Int): Int = a + b
 *                      @main def runFoo(): Unit = val r = add(2, 3); print(r)
 * Interpret musí vypsat "5".
 */
int main(void) {
  CodeGen cg;
  cg_init(&cg, stdout);
  cg_program_start(&cg, "runFoo");

  // def add(a: Int, b: Int): Int = a + b
  cg_function_start(&cg, "add");
  cg_define_variable(&cg, "a", 1);
  cg_define_variable(&cg, "b", 1);
  cg_pop_variable(&cg, "b", 1); // posledný argument je navrchu zásobníka
  cg_pop_variable(&cg, "a", 1);
  cg_push_variable(&cg, "a", 1);
  cg_push_variable(&cg, "b", 1);
  printf("ADDS\n"); // výsledok a + b ostane na zásobníku = návratová hodnota
  cg_function_end(&cg);

  // @main def runFoo(): Unit
  cg_function_start(&cg, "runFoo");
  cg_define_variable(&cg, "r", 1);
  printf("PUSHS ");
  cg_int(stdout, 2);
  printf("\nPUSHS ");
  cg_int(stdout, 3);
  printf("\nCALL $add\n");
  cg_pop_variable(&cg, "r", 1); // val r = add(2, 3)
  printf("WRITE ");
  cg_variable(&cg, "r", 1);
  printf("\nWRITE string@\\010\n");
  printf("PUSHS nil@nil\n"); // Unit funkcia vracia ()
  cg_function_end(&cg);

  cg_program_end(&cg);
  return 0;
}