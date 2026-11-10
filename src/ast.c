/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: ast.c
 * Popis: Abstraktní syntaktický strom (vnitřní reprezentace).
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "ast.h"

#include <stdlib.h>

/** Frees all strings and parameter nodes owned by the header. */
void ast_function_header_free(AstFunctionHeader *header) {
  free(header->name);
  AstParameter *parameter = header->parameters;
  while (parameter != NULL) {
    AstParameter *next = parameter->next;
    free(parameter->name);
    free(parameter);
    parameter = next;
  }
  *header = (AstFunctionHeader){0};
}
