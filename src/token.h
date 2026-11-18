/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: token.h
 * Popis: Společné tokeny a kurzor pro scanner, parser a analyzátor výrazů.
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef TOKEN_H
#define TOKEN_H

#include <stdbool.h>
#include <stddef.h>

#include "error.h"

typedef enum {
  TOKEN_EOF = 0,
  TOKEN_EOL,
  TOKEN_IMPORT,
  TOKEN_IDENTIFIER,
  TOKEN_DOT,
  TOKEN_STAR,
  TOKEN_MAIN, /**< The complete adjacent annotation @main. */
  TOKEN_DEF,
  TOKEN_LPAREN,
  TOKEN_RPAREN,
  TOKEN_COLON,
  TOKEN_COMMA,
  TOKEN_EQUAL,
  TOKEN_INT, /**< The keyword Int, not an integer literal. */
  TOKEN_DOUBLE,
  TOKEN_STRING,
  TOKEN_UNIT,
  TOKEN_INTEGER_LITERAL,
  TOKEN_DOUBLE_LITERAL,
  TOKEN_STRING_LITERAL,
  TOKEN_BOOLEAN_LITERAL,
  TOKEN_BOOLEAN,
  TOKEN_VAL,
  TOKEN_VAR,
  TOKEN_IF,
  TOKEN_THEN,
  TOKEN_ELSE,
  TOKEN_WHILE,
  TOKEN_DO,
  TOKEN_RETURN,
  TOKEN_SEMICOLON,
  TOKEN_PLUS,
  TOKEN_MINUS,
  TOKEN_SLASH,
  TOKEN_LESS,
  TOKEN_LESS_EQUAL,
  TOKEN_GREATER,
  TOKEN_GREATER_EQUAL,
  TOKEN_EQUAL_EQUAL,
  TOKEN_NOT_EQUAL,
  TOKEN_NOT,
  TOKEN_AND,
  TOKEN_OR,
} TokenKind;

typedef struct {
  TokenKind kind;
  /** Identifier or decoded string; borrowed until the next source call.
   * Copy text before advancing if an AST node needs to retain it. */
  const char *text;
  bool preceded_by_line_break; /**< Physical LF even inside parentheses. */
  union {
    long long integer;
    double decimal;
    bool boolean;
  } value;
  size_t line; /**< One-based source position; zero if not supplied. */
  size_t column;
  size_t indentation; /**< Leading spaces of this token's logical line. */
  bool starts_logical_line;
} Token;

/** ERR_OK means *out contains a complete token, including actual EOF.
 * On failure, the caller must ignore *out and propagate the error. */
typedef ErrorCode (*TokenSource)(void *context, Token *out);

/** Jeden společný proud pro parser i expr. current je aktuální token.
 * peek dovolí nahlédnout ještě o jeden token dopředu bez posunutí current. */
typedef struct {
  TokenSource next;
  void *context;
  Token current;
  Token lookahead;
  bool has_lookahead;
  /** Jen při peek: vlastní kopie textu current, aby jej zdroj nepřepsal. */
  char *saved_text;
  ErrorCode error;
  bool started;
} TokenStream;

/** Inicializuje nový proud a načte první token do current. */
ErrorCode token_stream_init(TokenStream *stream, TokenSource next,
                            void *context);

/** Posune current. Uložený lookahead použije dříve než další čtení zdroje.
 * EOF i chyba jsou trvalé: další volání už ze zdroje nic nečtou. */
ErrorCode token_stream_advance(TokenStream *stream);

/** Vrátí druh následujícího tokenu, current zůstane beze změny. Opakovaný
 * peek nečte znovu. Text current je platný i po peek, až do dalšího advance. */
ErrorCode token_stream_peek(TokenStream *stream, TokenKind *out);

/** Uvolní případnou kopii textu z peek a vynuluje proud. Zdroj nevlastní.
 * Volá ten, kdo proud inicializoval; expr jej pouze používá. */
void token_stream_destroy(TokenStream *stream);

#endif // TOKEN_H
