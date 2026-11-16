/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: token.h
 * Popis: Společné tokeny a kurzor pro scanner, parser a analyzátor výrazů.
 * Autoři: TODO jméno (xlogin00)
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

/** One shared lookahead. The parser and expr must advance this same cursor. */
typedef struct {
  TokenSource next;
  void *context;
  Token current;
  ErrorCode error;
  bool started;
} TokenStream;

/** Initializes the stream and reads the first lookahead token. */
ErrorCode token_stream_init(TokenStream *stream, TokenSource next,
                            void *context);

/** Reads the next token; EOF and source errors remain stable. */
ErrorCode token_stream_advance(TokenStream *stream);

#endif // TOKEN_H
