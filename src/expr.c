/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: expr.c
 * Popis: Precedenční syntaktická analýza výrazů.
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "expr.h"

#include <stdint.h>
#include <stdlib.h>

/** Initializes storage without prescribing precedence symbols or rules. */
void expr_stack_init(ExprStack *stack) {
  if (stack != NULL)
    *stack = (ExprStack){0};
}

/** Grows storage while retaining caller ownership if allocation fails. */
ErrorCode expr_stack_push(ExprStack *stack, ExprStackItem item) {
  if (stack == NULL)
    return ERR_INTERNAL;
  if (stack->count == stack->capacity) {
    size_t limit = SIZE_MAX / sizeof(*stack->items);
    if (stack->capacity >= limit)
      return ERR_INTERNAL;
    size_t capacity = stack->capacity == 0 ? 16 : stack->capacity;
    if (capacity > limit / 2)
      capacity = limit;
    else if (stack->capacity != 0)
      capacity *= 2;
    ExprStackItem *items = realloc(stack->items, capacity * sizeof(*items));
    if (items == NULL)
      return ERR_INTERNAL;
    stack->items = items;
    stack->capacity = capacity;
  }
  stack->items[stack->count++] = item;
  return ERR_OK;
}

/** Returns a borrowed view without removing the top item. */
const ExprStackItem *expr_stack_top(const ExprStack *stack) {
  return stack == NULL || stack->count == 0 ? NULL
                                            : &stack->items[stack->count - 1];
}

/** Removes one item and hands its subtree to the caller. */
ErrorCode expr_stack_pop(ExprStack *stack, ExprStackItem *out) {
  if (stack == NULL || out == NULL || stack->count == 0)
    return ERR_INTERNAL;
  *out = stack->items[--stack->count];
  return ERR_OK;
}

/** Cleans partial expressions that were not transferred to the result AST. */
void expr_stack_destroy(ExprStack *stack) {
  if (stack == NULL)
    return;
  for (size_t i = 0; i < stack->count; ++i)
    ast_expr_free(stack->items[i].expression);
  free(stack->items);
  *stack = (ExprStack){0};
}

/** Copies a terminal operand before a scanner can overwrite its text buffer. */
static ErrorCode operand_from_token(const Token *token, AstExpr **out) {
  switch (token->kind) {
  case TOKEN_INTEGER_LITERAL:
    *out = ast_expr_integer(token->value.integer);
    break;
  case TOKEN_DOUBLE_LITERAL:
    *out = ast_expr_double(token->value.decimal);
    break;
  case TOKEN_BOOLEAN_LITERAL:
    *out = ast_expr_boolean(token->value.boolean);
    break;
  case TOKEN_STRING_LITERAL:
    *out = ast_expr_string(token->text);
    break;
  case TOKEN_IDENTIFIER:
    *out = ast_expr_identifier(token->text);
    break;
  default:
    return ERR_OK; // Operators and parentheses have no operand tree.
  }
  return *out != NULL ? ERR_OK : ERR_INTERNAL;
}

/** Shifts one terminal; precedence decisions and handle markers stay separate.
 */
ErrorCode expr_shift(TokenStream *stream, ExprStack *stack) {
  if (stream == NULL || stack == NULL || !stream->started ||
      stream->next == NULL)
    return ERR_INTERNAL;
  if (stream->error != ERR_OK)
    return stream->error;
  if (stream->current.kind == TOKEN_EOF)
    return ERR_SYNTAX;
  ExprStackItem item = {.kind = EXPR_ITEM_TERMINAL,
                        .terminal = stream->current.kind};
  ErrorCode error = operand_from_token(&stream->current, &item.expression);
  if (error != ERR_OK)
    return error;
  error = expr_stack_push(stack, item);
  if (error != ERR_OK) {
    ast_expr_free(item.expression);
    return error;
  }
  return token_stream_advance(stream);
}

/** TODO (člen 1): inspect the handle, build its AST parent and replace it. */
ErrorCode expr_reduce(ExprStack *stack) {
  (void)stack;
  return ERR_INTERNAL;
}

/** Handoff point for precedence analysis; does not consume tokens yet. */
ErrorCode expr_parse(TokenStream *stream, AstExpr **out) {
  if (stream == NULL || out == NULL || *out != NULL || stream->next == NULL)
    return ERR_INTERNAL;
  if (stream->error != ERR_OK)
    return stream->error;
  if (!stream->started)
    return ERR_INTERNAL;
  ExprStack stack;
  expr_stack_init(&stack);
  // TODO (člen 1): initialize the bottom terminal and use the team's table.
  // Insert EXPR_ITEM_HANDLE where required, call expr_shift or expr_reduce,
  // then transfer the final tree to *out before destroying the stack.
  // Recognize outer delimiters without consuming them; handle calls for FUNEXP.
  ErrorCode error = ERR_INTERNAL;
  expr_stack_destroy(&stack);
  return error;
}
