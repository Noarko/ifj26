/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: walker_expr_test.c
 * Popis: Unit test AST walkera – výrazy poskladané ručne cez konštruktory AST.
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napísaný s Claude, prompt: "test pre cg_expr – ručne poskladaný AST,
 * typy nastavené ručne, kým nie je sémantika"
 */

#include <stdio.h>

#include "ast.h"
#include "codegen.h"

/** Nastaví typ uzla (inak to robí sémantika) a vráti ten istý uzol. */
static AstExpr *typed(AstExpr *expr, AstType type) {
  expr->type = type;
  return expr;
}

static AstExpr *num(long long v) {
  return typed(ast_expr_integer(v), AST_TYPE_INT);
}
static AstExpr *dbl(double v) {
  return typed(ast_expr_double(v), AST_TYPE_DOUBLE);
}
static AstExpr *str(const char *s) {
  return typed(ast_expr_string(s), AST_TYPE_STRING);
}
static AstExpr *bin(AstOperator op, AstExpr *l, AstExpr *r, AstType t) {
  return typed(ast_expr_binary(op, l, r), t);
}

/** Vygeneruje výraz, výsledok vypíše na samostatný riadok a strom uvoľní. */
static void check(CodeGen *cg, AstExpr *expr) {
  cg_expr(cg, expr);
  cg_pop_variable(cg, "r", 1);
  printf("WRITE ");
  cg_variable(cg, "r", 1);
  printf("\nWRITE string@\\010\n");
  ast_expr_free(expr);
}

int main(void) {
  CodeGen cg;
  cg_init(&cg, stdout);
  cg_program_start(&cg, "runFoo");
  cg_function_start(&cg, "runFoo");
  cg_define_variable(&cg, "r", 1);

  // 1 + 2.5 * 2 -> 6.0 = 0x1.8p+2
  check(&cg, bin(AST_OP_ADD, num(1),
                 bin(AST_OP_MULTIPLY, dbl(2.5), num(2), AST_TYPE_DOUBLE),
                 AST_TYPE_DOUBLE));
  // "IFJ" + "26" -> IFJ26
  check(&cg, bin(AST_OP_ADD, str("IFJ"), str("26"), AST_TYPE_STRING));
  // 7 / 2 -> 3
  check(&cg, bin(AST_OP_DIVIDE, num(7), num(2), AST_TYPE_INT));
  // 7 / 2.0 -> 3.5 = 0x1.cp+1
  check(&cg, bin(AST_OP_DIVIDE, num(7), dbl(2.0), AST_TYPE_DOUBLE));
  // -(3 + 4) -> -7
  check(&cg, typed(ast_expr_unary(AST_OP_NEGATE, bin(AST_OP_ADD, num(3), num(4),
                                                     AST_TYPE_INT)),
                   AST_TYPE_INT));
  // (10 - 4) * 3 -> 18
  check(&cg, bin(AST_OP_MULTIPLY,
                 bin(AST_OP_SUBTRACT, num(10), num(4), AST_TYPE_INT), num(3),
                 AST_TYPE_INT));
  // 1 < 2.5 -> true
  check(&cg, bin(AST_OP_LESS, num(1), dbl(2.5), AST_TYPE_BOOLEAN));
  // 3 >= 3 -> true
  check(&cg, bin(AST_OP_GREATER_EQUAL, num(3), num(3), AST_TYPE_BOOLEAN));
  // 2 == 2.0 -> true
  check(&cg, bin(AST_OP_EQUAL, num(2), dbl(2.0), AST_TYPE_BOOLEAN));

  cg_push_nil(&cg);
  cg_function_end(&cg);
  cg_program_end(&cg);
  return 0;
}