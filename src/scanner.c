/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: scanner.c
 * Popis: Lexikální analyzátor (konečný automat).
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "scanner.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>

/** Initializes storage; the caller keeps ownership of input. */
ErrorCode scanner_init(Scanner *scanner, FILE *input) {
  if (scanner == NULL || input == NULL)
    return ERR_INTERNAL;
  *scanner =
      (Scanner){.input = input, .line = 1, .column = 1, .at_line_start = true};
  return ERR_OK;
}

/** Buffers at most two characters without changing the consumed position. */
ErrorCode scanner_peek(Scanner *scanner, size_t distance, int *out) {
  if (scanner == NULL || scanner->input == NULL || out == NULL || distance >= 2)
    return ERR_INTERNAL;
  while (scanner->lookahead_count <= distance) {
    int ch = scanner->lookahead_count != 0 &&
                     scanner->lookahead[scanner->lookahead_count - 1] == EOF
                 ? EOF
                 : fgetc(scanner->input);
    if (ch == EOF && ferror(scanner->input))
      return ERR_INTERNAL;
    scanner->lookahead[scanner->lookahead_count++] = ch;
  }
  *out = scanner->lookahead[distance];
  return ERR_OK;
}

/** Removes the first buffered byte, preserving a cached EOF. */
ErrorCode scanner_take(Scanner *scanner, int *out) {
  ErrorCode error = scanner_peek(scanner, 0, out);
  if (error != ERR_OK || *out == EOF)
    return error;
  for (size_t i = 1; i < scanner->lookahead_count; ++i)
    scanner->lookahead[i - 1] = scanner->lookahead[i];
  scanner->lookahead_count--;
  if (*out == '\n') {
    scanner->line++;
    scanner->column = 1;
  } else {
    scanner->column++;
  }
  return ERR_OK;
}

/** Starts a fresh lexeme without allocating another buffer. */
void scanner_text_clear(Scanner *scanner) {
  if (scanner == NULL)
    return;
  scanner->text_length = 0;
  if (scanner->text != NULL)
    scanner->text[0] = '\0';
}

/** Grows safely and always terminates the stored text. */
ErrorCode scanner_text_append(Scanner *scanner, int ch) {
  if (scanner == NULL || ch < 0 || ch > UCHAR_MAX ||
      scanner->text_length > SIZE_MAX - 2)
    return ERR_INTERNAL;
  size_t needed = scanner->text_length + 2;
  if (needed > scanner->text_capacity) {
    size_t capacity = scanner->text_capacity != 0 ? scanner->text_capacity : 32;
    while (capacity < needed) {
      if (capacity > SIZE_MAX / 2) {
        capacity = needed;
        break;
      }
      capacity *= 2;
    }
    char *text = realloc(scanner->text, capacity);
    if (text == NULL)
      return ERR_INTERNAL;
    scanner->text = text;
    scanner->text_capacity = capacity;
  }
  scanner->text[scanner->text_length++] = (char)ch;
  scanner->text[scanner->text_length] = '\0';
  return ERR_OK;
}

/** TODO (člen 1): whitespace, indentation and comments.
 * Set ready for a completed EOL token; otherwise stop before the next lexeme.
 * Maintain comment_depth for nesting and line_break_pending for physical LF. */
static ErrorCode scan_layout(Scanner *scanner, Token *out, bool *ready) {
  (void)scanner;
  (void)out;
  *ready = false;
  return ERR_INTERNAL;
}

/** TODO (člen 1): identifiers, keywords and interpolation prefixes. */
static ErrorCode scan_identifier(Scanner *scanner, Token *out) {
  (void)scanner;
  (void)out;
  return ERR_INTERNAL;
}

/** TODO (člen 1): numeric automaton, suffixes and conversion to token values.
 */
static ErrorCode scan_number(Scanner *scanner, Token *out) {
  (void)scanner;
  (void)out;
  return ERR_INTERNAL;
}

/** TODO (člen 1): ordinary/multiline strings, escapes and decoded text. */
static ErrorCode scan_string(Scanner *scanner, Token *out) {
  (void)scanner;
  (void)out;
  return ERR_INTERNAL;
}

/** TODO (člen 1): punctuation, compound operators, @main and unknown bytes. */
static ErrorCode scan_operator(Scanner *scanner, Token *out) {
  (void)scanner;
  (void)out;
  return ERR_INTERNAL;
}

/** Entry point for the team's automaton, matching the shared TokenSource. */
ErrorCode scanner_next(void *context, Token *out) {
  Scanner *scanner = context;
  if (scanner == NULL || scanner->input == NULL || out == NULL)
    return ERR_INTERNAL;
  bool ready;
  ErrorCode error = scan_layout(scanner, out, &ready);
  if (error != ERR_OK || ready)
    return error;
  scanner_text_clear(scanner);
  int ch;
  error = scanner_peek(scanner, 0, &ch);
  if (error != ERR_OK)
    return error;
  *out = (Token){.line = scanner->line,
                 .column = scanner->column,
                 .indentation = scanner->logical_indentation,
                 .starts_logical_line = scanner->at_line_start,
                 .preceded_by_line_break = scanner->line_break_pending};
  // Readers fill kind/text/value and maintain the scanner's layout flags.
  if (ch == EOF) {
    out->kind = TOKEN_EOF;
    return ERR_OK;
  }
  if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_')
    return scan_identifier(scanner, out);
  if (ch >= '0' && ch <= '9')
    return scan_number(scanner, out);
  if (ch == '.') {
    int next;
    error = scanner_peek(scanner, 1, &next);
    if (error != ERR_OK)
      return error;
    if (next >= '0' && next <= '9')
      return scan_number(scanner, out);
  }
  if (ch == '"')
    return scan_string(scanner, out);
  return scan_operator(scanner, out);
}

/** Releases text borrowed by tokens, after all consumers have finished. */
void scanner_destroy(Scanner *scanner) {
  if (scanner == NULL)
    return;
  free(scanner->text);
  *scanner = (Scanner){0};
}
