/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: ast_logic_test.c
 * Popis: Propojení logických výrazů se skutečnými konstruktory AST.
 * AI (Codex), prompt: "Přidej do AST NOT, AND a OR, ať expr projde překladem."
 */

#include <assert.h>
#include <stdio.h>

#include "expr.h"
#include "scanner.h"

/** Ověří logické operátory, jejich prioritu a zachování konce výrazu. */
static void parse_logical_expression(void) {
  FILE *input = tmpfile();
  assert(input != NULL);
  assert(fputs("!true && false || true\n", input) >= 0);
  rewind(input);

  Scanner scanner;
  assert(scanner_init(&scanner, input) == ERR_OK);
  TokenStream stream;
  assert(token_stream_init(&stream, scanner_next, &scanner) == ERR_OK);
  AstExpr *expression = NULL;
  assert(expr_parse(&stream, &expression) == ERR_OK);
  assert(stream.current.kind == TOKEN_EOL);

  assert(expression != NULL && expression->kind == AST_EXPR_BINARY);
  assert(expression->as.binary.op == AST_OP_OR);
  const AstExpr *conjunction = expression->as.binary.left;
  assert(conjunction->kind == AST_EXPR_BINARY);
  assert(conjunction->as.binary.op == AST_OP_AND);
  const AstExpr *negation = conjunction->as.binary.left;
  assert(negation->kind == AST_EXPR_UNARY);
  assert(negation->as.unary.op == AST_OP_NOT);
  assert(negation->as.unary.operand->kind == AST_EXPR_BOOLEAN);
  assert(negation->as.unary.operand->as.boolean);
  assert(conjunction->as.binary.right->kind == AST_EXPR_BOOLEAN);
  assert(!conjunction->as.binary.right->as.boolean);
  assert(expression->as.binary.right->kind == AST_EXPR_BOOLEAN);
  assert(expression->as.binary.right->as.boolean);

  ast_expr_free(expression);
  token_stream_destroy(&stream);
  scanner_destroy(&scanner);
  fclose(input);
}

/** Chybná arita nesmí převzít operandy ani vytvořit neplatný uzel. */
static void reject_wrong_operator_arity(void) {
  AstExpr *left = ast_expr_boolean(true);
  AstExpr *right = ast_expr_boolean(false);
  assert(left != NULL && right != NULL);
  assert(ast_expr_unary(AST_OP_AND, left) == NULL);
  assert(ast_expr_unary(AST_OP_OR, left) == NULL);
  assert(ast_expr_binary(AST_OP_NOT, left, right) == NULL);
  assert(ast_expr_binary(AST_OP_NEGATE, left, right) == NULL);
  ast_expr_free(left);
  ast_expr_free(right);
}

/** Spustí regresní kontroly logických uzlů AST. */
int main(void) {
  parse_logical_expression();
  reject_wrong_operator_arity();
  puts("AST logical operators: OK");
  return 0;
}
