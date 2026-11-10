/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: ast.h
 * Popis: Abstraktní syntaktický strom (vnitřní reprezentace).
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef AST_H
#define AST_H

#include <stdbool.h>

typedef enum {
  AST_TYPE_UNSPECIFIED = 0,
  AST_TYPE_INT,
  AST_TYPE_DOUBLE,
  AST_TYPE_STRING,
  AST_TYPE_UNIT,
} AstType;

typedef struct AstParameter {
  char *name;
  AstType type;
  struct AstParameter *next;
} AstParameter;

/** Owns the function name and the linked list of parameters in source order. */
typedef struct {
  char *name;
  AstParameter *parameters;
  AstType return_type;
  bool is_main;
} AstFunctionHeader;

/** Releases the owned data and resets the header to an empty state. */
void ast_function_header_free(AstFunctionHeader *header);

#endif // AST_H
