/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: function_test.c
 * Popis: Unit test začátku a konce funkce, volání funkce a předávání
 *        argumentů a výsledku přes datový zásobník.
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napsán s Claude, prompt: "test funkcie add(a, b) volanej z main,
 * parametre a výsledok cez dátový zásobník podľa dema, slajd 51; volanie
 * ako samostatný príkaz s CLEARS"
 */

#include <stdio.h>

#include "codegen.h"

/**
 * Vygeneruje program:
 *   def add(a: Int, b: Int): Int = a + b
 *   @main def runFoo(): Unit =
 *     val r = add(2, 3)
 *     print(r)
 *     print("\n")
 *     add(10, 20)          // výsledek se zahodí
 * Interpret musí vypsat jen "5" a skončit s kódem 0.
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

  // val r = add(2, 3)
  cg_push_int(&cg, 2);
  cg_push_int(&cg, 3);
  cg_call(&cg, "add");
  cg_pop_variable(&cg, "r", 1);

  // print(r); print("\n")
  printf("WRITE ");
  cg_variable(&cg, "r", 1);
  printf("\nWRITE string@\\010\n");

  // add(10, 20) ako samostatný príkaz – výsledok sa zahodí
  cg_push_int(&cg, 10);
  cg_push_int(&cg, 20);
  cg_call(&cg, "add");
  cg_clear(&cg);

  // Unit funkcia vracia ()
  cg_push_nil(&cg);
  cg_function_end(&cg);

  cg_program_end(&cg);
  return 0;
}