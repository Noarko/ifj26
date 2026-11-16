/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: scanner.h
 * Popis: Lexikální analyzátor (konečný automat).
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef SCANNER_H
#define SCANNER_H

#include <stdio.h>

#include "token.h"

typedef struct {
  FILE *input; /**< Borrowed stream; scanner_destroy does not close it. */
  char *text;  /**< Scanner-owned buffer for identifiers and strings. */
  size_t text_capacity;
  size_t text_length;
  int lookahead[2]; /**< Buffered input; peek never changes line/column. */
  size_t lookahead_count;
  size_t line;
  size_t column;
  size_t parenthesis_depth;
  size_t comment_depth;
  size_t logical_indentation;
  bool at_line_start;
  bool line_break_pending;
  // TODO (člen 1): maintain layout/comment fields while recognizing tokens.
} Scanner;

/** Initializes a fresh or destroyed scanner without consuming input. */
ErrorCode scanner_init(Scanner *scanner, FILE *input);

/** Peeks zero or one character ahead; EOF is a value, not an error. */
ErrorCode scanner_peek(Scanner *scanner, size_t distance, int *out);

/** Consumes a character and updates its position; repeated EOF is stable. */
ErrorCode scanner_take(Scanner *scanner, int *out);

/** Resets the lexeme buffer, retaining its allocation. */
void scanner_text_clear(Scanner *scanner);

/** Appends a byte and terminating NUL, growing the buffer as needed. */
ErrorCode scanner_text_append(Scanner *scanner, int ch);

/** TokenSource adapter: context points to Scanner.
 * TODO: implement lexical analysis. Until then returns ERR_INTERNAL, not EOF.
 * Return TOKEN_EOL only for logical endings; retain physical LF in metadata.
 * Names and decoded strings may borrow scanner->text until the next call. */
ErrorCode scanner_next(void *context, Token *out);

/** Releases scanner-owned buffers, but leaves the input stream open. */
void scanner_destroy(Scanner *scanner);

#endif // SCANNER_H
