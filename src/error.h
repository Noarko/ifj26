/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: error.h
 * Popis: Návratové kódy překladače.
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef ERROR_H
#define ERROR_H

/** Return codes of the compiler (see specification, section 6). */
typedef enum {
  ERR_OK = 0,
  ERR_LEXICAL = 1,         ///< lexical error (lexeme, comment, indentation)
  ERR_SYNTAX = 2,          ///< syntax error (incl. missing prolog)
  ERR_UNDEFINED = 3,       ///< undefined function/variable/type, missing @main
  ERR_REDEFINITION = 4,    ///< redefinition of function/variable/type
  ERR_CALL = 5,            ///< wrong argument count/type, @main parameters
  ERR_TYPE = 6,            ///< type compatibility / inference error
  ERR_IMMUTABLE = 7,       ///< assignment to val or parameter
  ERR_SEMANTIC_OTHER = 10, ///< other semantic errors
  ERR_INTERNAL = 99        ///< internal error (e.g. allocation failure)
} ErrorCode;

#endif // ERROR_H
