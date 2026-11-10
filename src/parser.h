/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser.h
 * Popis: Syntaktická analýza rekurzivním sestupem.
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "error.h"

/** Temporary parser-side vocabulary for the prefix milestone. */
typedef enum {
  PARSER_TOKEN_EOF = 0,
  PARSER_TOKEN_EOL,
  PARSER_TOKEN_IMPORT,
  PARSER_TOKEN_IDENTIFIER,
  PARSER_TOKEN_DOT,
  PARSER_TOKEN_STAR,
  PARSER_TOKEN_MAIN,
  PARSER_TOKEN_DEF,
  PARSER_TOKEN_LPAREN,
  PARSER_TOKEN_RPAREN,
  PARSER_TOKEN_COLON,
  PARSER_TOKEN_COMMA,
  PARSER_TOKEN_EQUAL,
  PARSER_TOKEN_INT,
  PARSER_TOKEN_DOUBLE,
  PARSER_TOKEN_STRING,
  PARSER_TOKEN_UNIT,
} ParserTokenKind;

typedef struct {
  ParserTokenKind kind;
  const char *text; /**< Required for identifiers; valid until the next read. */
  bool preceded_by_line_break; /**< Physical line break since previous token. */
} ParserToken;

/** Returns a token (including EOF) on ERR_OK, or a source error otherwise. */
typedef ErrorCode (*ParserTokenSource)(void *context, ParserToken *out);

/** Parses the prolog and the first function header up to and including '='.
 * On success, fills an empty header owned by the caller; on error, leaves it
 * unchanged. No token after '=' is read. */
ErrorCode parser_parse_prefix(ParserTokenSource next, void *context,
                              AstFunctionHeader *out);

#endif // PARSER_H
