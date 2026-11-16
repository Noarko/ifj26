/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: ast.c
 * Popis: Abstraktní syntaktický strom (vnitřní reprezentace).
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "ast.h"

#include <stdlib.h>
#include <string.h>

/** Allocates an empty expression without deriving its semantic type. */
static AstExpr *new_expression(AstExprKind kind) {
  AstExpr *expression = calloc(1, sizeof(*expression));
  if (expression != NULL) {
    expression->kind = kind;
    expression->type = AST_TYPE_UNSPECIFIED;
  }
  return expression;
}

/** Makes a string independent of scanner-owned storage. */
static char *copy_text(const char *text) {
  if (text == NULL)
    return NULL;
  size_t size = strlen(text) + 1;
  char *copy = malloc(size);
  if (copy != NULL)
    memcpy(copy, text, size);
  return copy;
}

/** Creates an integer literal node. */
AstExpr *ast_expr_integer(long long value) {
  AstExpr *expression = new_expression(AST_EXPR_INTEGER);
  if (expression != NULL)
    expression->as.integer = value;
  return expression;
}

/** Creates a double literal node. */
AstExpr *ast_expr_double(double value) {
  AstExpr *expression = new_expression(AST_EXPR_DOUBLE);
  if (expression != NULL)
    expression->as.decimal = value;
  return expression;
}

/** Creates a Boolean literal node for BOOLTHEN. */
AstExpr *ast_expr_boolean(bool value) {
  AstExpr *expression = new_expression(AST_EXPR_BOOLEAN);
  if (expression != NULL)
    expression->as.boolean = value;
  return expression;
}

/** Creates the Unit value, independently of its source syntax. */
AstExpr *ast_expr_unit(void) { return new_expression(AST_EXPR_UNIT); }

/** Copies a string or identifier into a new node. */
static AstExpr *text_expression(AstExprKind kind, const char *text) {
  if (text == NULL)
    return NULL;
  AstExpr *expression = new_expression(kind);
  if (expression == NULL)
    return NULL;
  expression->as.text = copy_text(text);
  if (expression->as.text == NULL) {
    free(expression);
    return NULL;
  }
  return expression;
}

/** Creates a decoded string literal with independent storage. */
AstExpr *ast_expr_string(const char *value) {
  return text_expression(AST_EXPR_STRING, value);
}

/** Creates an identifier without resolving it in the symbol table. */
AstExpr *ast_expr_identifier(const char *name) {
  return text_expression(AST_EXPR_IDENTIFIER, name);
}

/** Creates an empty named call; arguments are appended separately. */
AstExpr *ast_expr_call(const char *name) {
  if (name == NULL)
    return NULL;
  AstExpr *expression = new_expression(AST_EXPR_CALL);
  if (expression == NULL)
    return NULL;
  expression->as.call.name = copy_text(name);
  if (expression->as.call.name == NULL) {
    free(expression);
    return NULL;
  }
  return expression;
}

/** Adopts an operand without performing the operation. */
AstExpr *ast_expr_unary(AstOperator op, AstExpr *operand) {
  if (operand == NULL || (op != AST_OP_NEGATE && op != AST_OP_NOT))
    return NULL;
  AstExpr *expression = new_expression(AST_EXPR_UNARY);
  if (expression != NULL) {
    expression->as.unary.op = op;
    expression->as.unary.operand = operand;
  }
  return expression;
}

/** Adopts independent subtrees; operator semantics are checked later. */
AstExpr *ast_expr_binary(AstOperator op, AstExpr *left, AstExpr *right) {
  if (left == NULL || right == NULL || left == right || op < AST_OP_ADD ||
      op > AST_OP_OR)
    return NULL;
  AstExpr *expression = new_expression(AST_EXPR_BINARY);
  if (expression != NULL) {
    expression->as.binary.op = op;
    expression->as.binary.left = left;
    expression->as.binary.right = right;
  }
  return expression;
}

/** Appends an argument without copying or evaluating its expression. */
ErrorCode ast_expr_call_add_argument(AstExpr *call, AstExpr *argument) {
  if (call == NULL || call->kind != AST_EXPR_CALL || argument == NULL ||
      call == argument)
    return ERR_INTERNAL;
  AstExprArgument *item = malloc(sizeof(*item));
  if (item == NULL)
    return ERR_INTERNAL;
  *item = (AstExprArgument){.expression = argument};
  if (call->as.call.last_argument != NULL)
    call->as.call.last_argument->next = item;
  else
    call->as.call.arguments = item;
  call->as.call.last_argument = item;
  call->as.call.argument_count++;
  return ERR_OK;
}

/** Releases nested trees, copied text and call argument list entries. */
void ast_expr_free(AstExpr *expression) {
  if (expression == NULL)
    return;
  switch (expression->kind) {
  case AST_EXPR_STRING:
  case AST_EXPR_IDENTIFIER:
    free(expression->as.text);
    break;
  case AST_EXPR_UNARY:
    ast_expr_free(expression->as.unary.operand);
    break;
  case AST_EXPR_BINARY:
    ast_expr_free(expression->as.binary.left);
    ast_expr_free(expression->as.binary.right);
    break;
  case AST_EXPR_CALL: {
    free(expression->as.call.name);
    AstExprArgument *item = expression->as.call.arguments;
    while (item != NULL) {
      AstExprArgument *next = item->next;
      ast_expr_free(item->expression);
      free(item);
      item = next;
    }
    break;
  }
  default:
    break;
  }
  free(expression);
}

/** Frees all strings and parameter nodes owned by the header. */
void ast_function_header_free(AstFunctionHeader *header) {
  free(header->name);
  AstParameter *parameter = header->parameters;
  while (parameter != NULL) {
    AstParameter *next = parameter->next;
    free(parameter->name);
    free(parameter);
    parameter = next;
  }
  *header = (AstFunctionHeader){0};
}
