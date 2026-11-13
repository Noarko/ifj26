/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: io_test.c
 * Popis: Unit test vestavěných funkcí print, readLine, readInt, readDouble.
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napsán s Claude, prompt: "test vstupu a výstupu – readInt
 * s platným, neplatným a hraničným vstupom, readDouble, readLine a EOF,
 * print Unit a val u = print(42)"
 */

#include <stdio.h>

#include "codegen.h"

/** Vypíše nový řádek. */
static void newline(void) { printf("WRITE string@\\010\n"); }

/** Zavolá print jako samostatný příkaz (výsledek Unit se zahodí). */
static void print_stmt(CodeGen *cg) {
  cg_print(cg);
  cg_clear(cg);
}

/**
 * Vstup: "42\nabc\n2147483647\n2147483648\n-2147483648\n-2147483649\n3.5\nhello\n"
 * Výstup: 42, 0, 2147483647, 0, -2147483648, 0, 0x1.cp+1, hello, (), 42()
 */
int main(void) {
  CodeGen cg;
  cg_init(&cg, stdout);
  cg_program_start(&cg, "runFoo");
  cg_function_start(&cg, "runFoo");
  cg_define_variable(&cg, "u", 1);

  cg_read_int(&cg); // "42"          -> 42
  print_stmt(&cg);
  newline();

  cg_read_int(&cg); // "abc"         -> neplatné -> 0
  print_stmt(&cg);
  newline();

  cg_read_int(&cg); // "2147483647"  -> najväčší Int
  print_stmt(&cg);
  newline();

  cg_read_int(&cg); // "2147483648"  -> mimo rozsahu -> 0
  print_stmt(&cg);
  newline();

  cg_read_int(&cg); // "-2147483648" -> najmenší Int
  print_stmt(&cg);
  newline();

  cg_read_int(&cg); // "-2147483649" -> mimo rozsahu -> 0
  print_stmt(&cg);
  newline();

  cg_read_double(&cg); // "3.5" -> 0x1.cp+1
  print_stmt(&cg);
  newline();

  cg_read_line(&cg); // "hello\n" (vrátane nového riadku)
  print_stmt(&cg);

  cg_read_line(&cg); // EOF -> "" (nič sa nevypíše)
  print_stmt(&cg);

  cg_push_nil(&cg); // print(())
  cg_print_unit(&cg);
  cg_clear(&cg);
  newline();

  // val u = print(42); print(u)  -> "42()"
  cg_push_int(&cg, 42);
  cg_print(&cg);
  cg_pop_variable(&cg, "u", 1);
  cg_push_variable(&cg, "u", 1);
  cg_print_unit(&cg);
  cg_clear(&cg);
  newline();

  cg_push_nil(&cg);
  cg_function_end(&cg);
  cg_program_end(&cg);
  return 0;
}