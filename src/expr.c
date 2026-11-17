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
#include <stdbool.h>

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

enum {PREC_NONE = 0, PREC_UNARY = 7};

int binary_precedence(TokenKind kind) {
    switch (kind) {
    case TOKEN_OR: return 1;
    case TOKEN_AND: return 2;
    case TOKEN_EQUAL_EQUAL:
    case TOKEN_NOT_EQUAL: return 3;
    case TOKEN_LESS:
    case TOKEN_LESS_EQUAL:
    case TOKEN_GREATER:
    case TOKEN_GREATER_EQUAL: return 4;
    case TOKEN_PLUS:
    case TOKEN_MINUS: return 5;
    case TOKEN_STAR:
    case TOKEN_SLASH: return 6;
    default: return PREC_NONE;
    }
}
AstOperator ast_operator(TokenKind kind, bool unary) {
    switch (kind) {
    case TOKEN_MINUS: return unary ? AST_OP_NEGATE : AST_OP_SUBTRACT;
    case TOKEN_NOT: return AST_OP_NOT;
    case TOKEN_PLUS: return AST_OP_ADD;
    case TOKEN_STAR: return AST_OP_MULTIPLY;
    case TOKEN_SLASH: return AST_OP_DIVIDE;
    case TOKEN_LESS: return AST_OP_LESS;
    case TOKEN_LESS_EQUAL: return AST_OP_LESS_EQUAL;
    case TOKEN_GREATER: return AST_OP_GREATER;
    case TOKEN_GREATER_EQUAL: return AST_OP_GREATER_EQUAL;
    case TOKEN_EQUAL_EQUAL: return AST_OP_EQUAL;
    case TOKEN_NOT_EQUAL: return AST_OP_NOT_EQUAL;
    case TOKEN_AND: return AST_OP_AND;
    default: return AST_OP_OR;
    }
}

bool is_unary_operator(TokenKind kind) {
    return kind == TOKEN_PLUS || kind == TOKEN_MINUS || kind == TOKEN_NOT;
}
bool is_operand_token(TokenKind kind) {
    return kind == TOKEN_INTEGER_LITERAL || kind == TOKEN_DOUBLE_LITERAL ||
            kind == TOKEN_STRING_LITERAL || kind == TOKEN_BOOLEAN_LITERAL ||
            kind == TOKEN_IDENTIFIER;
}

bool is_nonterminal(const ExprStack *stack, size_t index) {
    return stack->items[index].kind == EXPR_ITEM_NONTERMINAL;
}

size_t top_terminal(const ExprStack *stack) {
    size_t i = stack->count;
    while (i > 0 && stack->items[i - 1].kind != EXPR_ITEM_TERMINAL){
        --i;
    }
    return i - 1;
}

bool is_unary_at(const ExprStack *stack, size_t index) {
    return index == 0 || !is_nonterminal(stack, index - 1);
}

int stack_precedence(const ExprStack *stack, size_t index) {
    TokenKind kind = stack->items[index].terminal;
    if (is_unary_at(stack, index) && is_unary_operator(kind))
        return PREC_UNARY;
    return binary_precedence(kind);
}

AstExpr *pop_expression(ExprStack *stack) {
    ExprStackItem item;
    if (expr_stack_pop(stack, &item) != ERR_OK)
        return NULL;
    return item.expression;
}

ErrorCode push_expression(ExprStack *stack, AstExpr *expression) {
    if (expression == NULL)
        return ERR_INTERNAL;
    ExprStackItem item = {.kind = EXPR_ITEM_NONTERMINAL, .expression = expression};
    ErrorCode error = expr_stack_push(stack, item);
    if (error != ERR_OK)
        ast_expr_free(expression);
    return error;
}

ErrorCode expr_reduce(ExprStack *stack) {
    if (stack == NULL)
        return ERR_INTERNAL;
    size_t n = stack->count;
    const ExprStackItem *items = stack->items;
    if (n >= 2 && items[n - 1].kind == EXPR_ITEM_TERMINAL &&
        items[n - 1].terminal == TOKEN_RPAREN &&
        items[n - 2].kind == EXPR_ITEM_TERMINAL &&
        items[n - 2].terminal == TOKEN_LPAREN) {
        ExprStackItem rparen, lparen;
        if (expr_stack_pop(stack, &rparen) != ERR_OK ||
            expr_stack_pop(stack, &lparen) != ERR_OK)
            return ERR_INTERNAL;
        return push_expression(stack, ast_expr_unit());
    }
    if (n >= 3 && items[n - 1].kind == EXPR_ITEM_TERMINAL &&
        items[n - 1].terminal == TOKEN_RPAREN && is_nonterminal(stack, n -2) &&
        items[n - 3].kind == EXPR_ITEM_TERMINAL &&
        items[n - 3].terminal == TOKEN_LPAREN) {
        ExprStackItem rparen, inner, lparen;
        if (expr_stack_pop(stack, &rparen) != ERR_OK || expr_stack_pop(stack, &inner) != ERR_OK ||
            expr_stack_pop(stack, &lparen) != ERR_OK)
            return ERR_INTERNAL;
        return push_expression(stack, inner.expression);
    }
    if (n < 2 || !is_nonterminal(stack, n - 1) || items[n - 2].kind != EXPR_ITEM_TERMINAL)
        return ERR_SYNTAX;
    TokenKind op = items[n - 2].terminal;
    if (is_unary_at(stack, n - 2)) {
        if (!is_unary_operator(op))
            return ERR_SYNTAX;
        AstExpr *operand = pop_expression(stack);
        ExprStackItem op_item;
        if (expr_stack_pop(stack, &op_item) != ERR_OK) {
            ast_expr_free(operand);
            return ERR_INTERNAL;
        }
        if (op == TOKEN_PLUS)
            return push_expression(stack, operand);
        AstExpr *node = ast_expr_unary(ast_operator(op,true), operand);
        if (node == NULL)
            ast_expr_free(operand);
        return push_expression(stack, node);
    }
    if (binary_precedence(op) == PREC_NONE || n < 3)
        return ERR_SYNTAX;
    AstExpr *right = pop_expression(stack);
    ExprStackItem op_item;
    if (expr_stack_pop(stack, &op_item) != ERR_OK) {
        ast_expr_free(right);
        return ERR_INTERNAL;
    }
    AstExpr *left = pop_expression(stack);
    AstExpr *node = ast_expr_binary(ast_operator(op, false), left, right);
    if (node == NULL) {
        ast_expr_free(left);
        ast_expr_free(right);
    }
    return push_expression(stack, node);
}
ErrorCode shift_operand(TokenStream *stream, ExprStack *stack) {
    size_t before = stack->count;
    ErrorCode error = expr_shift(stream, stack);
    if (stack->count > before)
        stack->items[stack->count - 1].kind = EXPR_ITEM_NONTERMINAL;
    return error;
}
ErrorCode reduce_while_higher(ExprStack *stack, TokenKind incoming) {
    int incoming_prec = binary_precedence(incoming);
    for (;;) {
        int top_prec = stack_precedence(stack, top_terminal(stack));
        if (top_prec == PREC_NONE || top_prec < incoming_prec)
            return ERR_OK;
        if (top_prec == incoming_prec && (incoming_prec == 3 || incoming_prec == 4))
            return ERR_SYNTAX;
        ErrorCode error = expr_reduce(stack);
        if (error != ERR_OK)
            return error;
    }
}

/* */
ErrorCode expr_parse(TokenStream *stream, AstExpr **out) {
  if (stream == NULL || out == NULL || *out != NULL || stream->next == NULL)
    return ERR_INTERNAL;
  if (stream->error != ERR_OK)
    return stream->error;
  if (!stream->started)
    return ERR_INTERNAL;
  ExprStack stack;
  expr_stack_init(&stack);
  ExprStackItem bottom = {.kind = EXPR_ITEM_TERMINAL, .terminal = TOKEN_EOF};
  ErrorCode error = expr_stack_push(&stack, bottom);
  bool expect_operand = true;
  size_t depth = 0;
  while (error == ERR_OK) {
    TokenKind kind = stream->current.kind;
    if (expect_operand) {
        if (is_operand_token(kind)) {
            error = shift_operand(stream, &stack);
            expect_operand = false;
        }
        else if (kind == TOKEN_LPAREN) {
            error = expr_shift(stream, &stack);
            depth++;
        }
        else if (is_unary_operator(kind)) {
            error = expr_shift(stream, &stack);
        }
        else if (kind == TOKEN_RPAREN && depth > 0 &&
                expr_stack_top(&stack)->terminal == TOKEN_LPAREN &&
                expr_stack_top(&stack)->kind == EXPR_ITEM_TERMINAL) {
            error = expr_shift(stream, &stack);
            if (error == ERR_OK)
                error = expr_reduce(&stack);
            depth--;
            expect_operand = false;
        }
        else {
            error = ERR_SYNTAX;
        }
    }
    else if (binary_precedence(kind) != PREC_NONE) {
        error = reduce_while_higher(&stack, kind);
        if (error == ERR_OK)
            error = expr_shift(stream, &stack);
        expect_operand = true; 
    }
    else if (kind == TOKEN_RPAREN && depth > 0) {
        while (error == ERR_OK && stack_precedence(&stack, top_terminal(&stack)) != PREC_NONE) {
            error = expr_reduce(&stack);
        }
        if (error == ERR_OK)
            error = expr_shift(stream, &stack);
        if (error == ERR_OK)
            error = expr_reduce(&stack);
        depth--;
    }
    else {
        break;
    }
    }
    if (error == ERR_OK && (expect_operand || depth > 0))
        error = ERR_SYNTAX;
    while (error == ERR_OK && stack.count > 2) {
        error = expr_reduce(&stack);
    }
    if (error == ERR_OK && stack.count == 2 && is_nonterminal(&stack, 1)) {
        ExprStackItem result;
        error = expr_stack_pop(&stack, &result);
        if (error == ERR_OK)
            *out = result.expression;
    }
    else if (error == ERR_OK) {
        error = ERR_SYNTAX;
    }
    expr_stack_destroy(&stack);
    return error;
}