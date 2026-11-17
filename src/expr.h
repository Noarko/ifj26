/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: expr.h
 * Popis: Precedenční syntaktická analýza výrazů.
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef EXPR_H
#define EXPR_H

#include "ast.h"
#include "token.h"

typedef enum {
  EXPR_ITEM_TERMINAL,
  EXPR_ITEM_NONTERMINAL,
  EXPR_ITEM_HANDLE,
} ExprStackItemKind;

typedef struct {
  ExprStackItemKind kind;
  TokenKind terminal;
  AstExpr *expression; /**< Optional owned operand/subtree. */
} ExprStackItem;

typedef struct {
  ExprStackItem *items;
  size_t count;
  size_t capacity;
} ExprStack;

/** Initializes an empty stack. */
void expr_stack_init(ExprStack *stack);

/** Push takes ownership of item.expression only on success. */
ErrorCode expr_stack_push(ExprStack *stack, ExprStackItem item);

/** Borrowed top item, or NULL when empty; invalidated by stack changes. */
const ExprStackItem *expr_stack_top(const ExprStack *stack);

/** Pop transfers ownership to out; an empty stack is an internal error. */
ErrorCode expr_stack_pop(ExprStack *stack, ExprStackItem *out);

/** Releases every subtree still owned by the stack, including on parse errors.
 */
void expr_stack_destroy(ExprStack *stack);

/** Mechanically shifts current to the stack and advances the shared stream.
 * Copies identifier/string text into an AST operand before the next read.
 * The caller decides when shifting/handle marking is valid using its table.
 * If advancing fails, the shifted item remains owned by the stack. */
ErrorCode expr_shift(TokenStream *stream, ExprStack *stack);

/** Reduces the top of the stack: E -> ( E ), E -> ( ), E -> op E, E -> E op E.
 * ERR_SYNTAX (stack unchanged) if the top does not form such a pattern. */
ErrorCode expr_reduce(ExprStack *stack);

/** Parses an expression starting at stream->current and produces an owned AST.
 * Share this stream with the parser, including any lookahead already read.
 * On success leave the first outer delimiter (e.g. EOL, ';', ',', ')', then,
 * do, EOF)
 * unconsumed in stream->current. Parentheses inside the expression are
 * consumed. Copy borrowed token text before advancing if the resulting AST
 * retains it.
 * Syntax errors give ERR_SYNTAX (e.g. missing operand, a < b < c); lexical
 * errors from the scanner are propagated. The caller supplies *out == NULL;
 * no partial AST is returned on failure. Function calls (FUNEXP) are left to
 * the parser. */
ErrorCode expr_parse(TokenStream *stream, AstExpr **out);

#endif // EXPR_H