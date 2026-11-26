/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: token.h
 * Popis: Společné tokeny a kurzor pro scanner, parser a analyzátor výrazů.
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 * AI (Codex), prompt: "okay, tak scanner + expr + paser + ast můžeš
 * upravovat jak chces.. zatim nesahej do semantiky a code genu"
 */

#ifndef TOKEN_H
#define TOKEN_H

#include <stdbool.h>
#include <stddef.h>

#include "error.h"

/** Druh lexému, oddělovače nebo značky řízené scannerem. */
typedef enum {
  TOKEN_EOF = 0,
  TOKEN_EOL, /**< Konec neprázdného logického řádku. */
  TOKEN_IMPORT,
  TOKEN_IDENTIFIER,
  TOKEN_DOT,
  TOKEN_STAR,
  TOKEN_MAIN, /**< Celá anotace @main včetně zavináče. */
  TOKEN_DEF,
  TOKEN_LPAREN,
  TOKEN_RPAREN,
  TOKEN_COLON,
  TOKEN_COMMA,
  TOKEN_EQUAL,
  TOKEN_INT, /**< Klíčové slovo Int v typové anotaci. */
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
  TOKEN_FOR,
  TOKEN_GENERATOR, /**< Šipka <- v hlavičce generátoru. */
  TOKEN_TYPE,
  TOKEN_CASE,
  TOKEN_CLASS,
  TOKEN_MATCH,
  TOKEN_WILDCARD, /**< Samostatné podtržítko ve vzoru. */
  TOKEN_PIPE,     /**< Oddělovač členů sjednoceného typu. */
  TOKEN_ARROW,    /**< Šipka => u funkčního typu, lambdy nebo větve case. */
  TOKEN_LIST,
  TOKEN_LBRACKET,
  TOKEN_RBRACKET,
  TOKEN_CONCAT, /**< Operátor ++ pro spojení seznamů. */
  TOKEN_EXTENSION,
  /* Tokeny interpolace oddělují text řetězce od vložených výrazů. */
  TOKEN_INTERPOLATION_START,
  TOKEN_INTERPOLATION_TEXT,
  TOKEN_INTERPOLATION_IDENTIFIER,
  TOKEN_INTERPOLATION_EXPRESSION,
  TOKEN_INTERPOLATION_CLOSE,
  TOKEN_INTERPOLATION_END,
} TokenKind;

typedef struct {
  TokenKind kind;
  /** Text lexému je vypůjčený do dalšího volání zdroje. Pokud ho AST
   * potřebuje uchovat, zkopíruje ho před posunem proudu. */
  const char *text;
  bool preceded_by_line_break; /**< Fyzický LF, i uvnitř závorek. */
  union {
    long long integer;
    double decimal;
    bool boolean;
  } value;
  size_t line; /**< Zdrojový řádek od 1, případně 0 bez údajů o pozici. */
  size_t column;
  size_t indentation; /**< Počet úvodních mezer logického řádku tokenu. */
  bool starts_logical_line;
} Token;

/** Při ERR_OK obsahuje *out úplný token, včetně případného EOF.
 * Při chybě volající předá návratový kód a *out ignoruje. */
typedef ErrorCode (*TokenSource)(void *context, Token *out);

/** Jeden společný proud pro parser i expr. current je aktuální token.
 * peek dovolí nahlédnout ještě o jeden token dopředu bez posunutí current. */
typedef struct {
  TokenSource next;
  void *context;
  Token current;
  Token lookahead;
  bool has_lookahead;
  /** Dočasná kopie textu current chrání jeho obsah při čtení lookaheadu. */
  char *saved_text;
  ErrorCode error;
  bool started;
} TokenStream;

/** Inicializuje nový proud a načte první token do current. */
ErrorCode token_stream_init(TokenStream *stream, TokenSource next,
                            void *context);

/** Posune current. Nejdřív využije případný předem načtený token.
 * Po EOF nebo chybě už zdroj znovu nevolá. */
ErrorCode token_stream_advance(TokenStream *stream);

/** Vrátí druh následujícího tokenu, current zůstane beze změny. Opakovaný
 * peek nečte znovu. Text current je platný i po peek, až do dalšího advance. */
ErrorCode token_stream_peek(TokenStream *stream, TokenKind *out);

/** Uvolní kopii textu a vynuluje proud. Životnost zdroje řídí volající.
 * Analyzátor výrazů pracuje s proudem vypůjčeným od parseru. */
void token_stream_destroy(TokenStream *stream);

#endif // TOKEN_H
