/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: io_test.c
 * Popis: Unit test vestavěných funkcí print, readLine, readInt, readDouble.
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napsán s Claude, prompt: "test vstupu a výstupu – readInt
 * s platným a neplatným vstupom, readDouble, readLine a EOF, print Unit"
 */

#include <stdio.h>

#include "codegen.h"

/** Vypíše nový řádek. */
static void newline(void) { printf("WRITE string@\\010\n"); }

/**
 * Vstup: "42\nabc\n3.5\nhello\n"
 * Očekávaný výstup: 42, 0, 0x1.cp+1, hello, (prázdný řetězec při EOF), ()
 */
int main(void) {
  CodeGen cg;
  cg_init(&cg, stdout);
  cg_program_start(&cg, "runFoo");
  cg_function_start(&cg, "runFoo");

  cg_read_int(&cg); // "42"  -> 42
  cg_print(&cg);
  newline();

  cg_read_int(&cg); // "abc" -> neplatné -> 0
  cg_print(&cg);
  newline();

  cg_read_double(&cg); // "3.5" -> 0x1.cp+1
  cg_print(&cg);
  newline();

  cg_read_line(&cg); // "hello\n" (vrátane nového riadku)
  cg_print(&cg);

  cg_read_line(&cg); // EOF -> "" (nič sa nevypíše)
  cg_print(&cg);

  cg_push_nil(&cg); // print(())
  cg_print_unit(&cg);
  newline();

  cg_push_nil(&cg);
  cg_function_end(&cg);
  cg_program_end(&cg);
  return 0;
}