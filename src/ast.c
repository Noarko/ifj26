/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: ast.c
 * Popis: Abstraktní syntaktický strom (vnitřní reprezentace).
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 * AI (Codex), prompt: "Přidej do AST NOT, AND a OR, ať expr projde překladem."
 */

#include "ast.h"

#include <stdlib.h>
#include <string.h>

/** Nuluje uzel, ale neodvozuje jeho typ; ten doplní sémantická analýza. */
static AstExpr *new_expression(AstExprKind kind) {
  AstExpr *expression = calloc(1, sizeof(*expression));
  if (expression != NULL) {
    expression->kind = kind;
    expression->type = AST_TYPE_UNSPECIFIED;
  }
  return expression;
}

/** Oddělí životnost textu ve stromu od opakovaně používaného bufferu scanneru.
 */
static char *copy_text(const char *text) {
  if (text == NULL) {
    return NULL;
  }
  size_t size = strlen(text) + 1;
  char *copy = malloc(size);
  if (copy != NULL) {
    memcpy(copy, text, size);
  }
  return copy;
}

/** Uloží hodnotu celočíselného literálu. */
AstExpr *ast_expr_integer(long long value) {
  AstExpr *expression = new_expression(AST_EXPR_INTEGER);
  if (expression != NULL) {
    expression->as.integer = value;
  }
  return expression;
}

/** Uloží hodnotu desetinného literálu. */
AstExpr *ast_expr_double(double value) {
  AstExpr *expression = new_expression(AST_EXPR_DOUBLE);
  if (expression != NULL) {
    expression->as.decimal = value;
  }
  return expression;
}

/** Zachovává konstruktor, který používá existující rozhraní expr.c. */
AstExpr *ast_expr_boolean(bool value) {
  AstExpr *expression = new_expression(AST_EXPR_BOOLEAN);
  if (expression != NULL) {
    expression->as.boolean = value;
  }
  return expression;
}

/** Hodnota Unit nepotřebuje žádná další data v unionu. */
AstExpr *ast_expr_unit(void) { return new_expression(AST_EXPR_UNIT); }

/** Společný konstruktor řetězce a identifikátoru s vlastní kopií textu. */
static AstExpr *text_expression(AstExprKind kind, const char *text) {
  if (text == NULL) {
    return NULL;
  }
  AstExpr *expression = new_expression(kind);
  if (expression == NULL) {
    return NULL;
  }
  expression->as.text = copy_text(text);
  if (expression->as.text == NULL) {
    free(expression);
    return NULL;
  }
  return expression;
}

/** Přijímá již dekódovaný obsah řetězce od scanneru. */
AstExpr *ast_expr_string(const char *value) {
  return text_expression(AST_EXPR_STRING, value);
}

/** Uloží jméno; jeho vyhledání v tabulce symbolů patří sémantice. */
AstExpr *ast_expr_identifier(const char *name) {
  return text_expression(AST_EXPR_IDENTIFIER, name);
}

/** Vytvoří pojmenované volání bez argumentů; ty přidává parser postupně. */
AstExpr *ast_expr_call(const char *name) {
  if (name == NULL) {
    return NULL;
  }
  AstExpr *expression = new_expression(AST_EXPR_CALL);
  if (expression == NULL) {
    return NULL;
  }
  expression->as.call.name = copy_text(name);
  if (expression->as.call.name == NULL) {
    free(expression);
    return NULL;
  }
  return expression;
}

/** Převezme operand, ale samotnou operaci nevyhodnocuje. */
AstExpr *ast_expr_unary(AstOperator op, AstExpr *operand) {
  if (operand == NULL || (op != AST_OP_NEGATE && op != AST_OP_NOT)) {
    return NULL;
  }
  AstExpr *expression = new_expression(AST_EXPR_UNARY);
  if (expression != NULL) {
    expression->as.unary.op = op;
    expression->as.unary.operand = operand;
  }
  return expression;
}

/** Převezme dva samostatné podstromy; slučitelnost jejich typů řeší sémantika.
 */
AstExpr *ast_expr_binary(AstOperator op, AstExpr *left, AstExpr *right) {
  if (left == NULL || right == NULL || left == right || op < AST_OP_ADD ||
      op > AST_OP_OR) {
    return NULL;
  }
  AstExpr *expression = new_expression(AST_EXPR_BINARY);
  if (expression != NULL) {
    expression->as.binary.op = op;
    expression->as.binary.left = left;
    expression->as.binary.right = right;
  }
  return expression;
}

/** Připojí argument bez kopírování stromu a bez vyhodnocení jeho hodnoty. */
ErrorCode ast_expr_call_add_argument(AstExpr *call, AstExpr *argument) {
  if (call == NULL || call->kind != AST_EXPR_CALL || argument == NULL ||
      call == argument) {
    return ERR_INTERNAL;
  }
  AstExprArgument *item = malloc(sizeof(*item));
  if (item == NULL) {
    return ERR_INTERNAL;
  }
  *item = (AstExprArgument){.expression = argument};
  if (call->as.call.last_argument != NULL) {
    call->as.call.last_argument->next = item;
  } else {
    call->as.call.arguments = item;
  }
  call->as.call.last_argument = item;
  call->as.call.argument_count++;
  return ERR_OK;
}

/** Podle kind uvolní aktivní větev unionu, její potomky a nakonec samotný uzel.
 */
void ast_expr_free(AstExpr *expression) {
  if (expression == NULL) {
    return;
  }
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

/** Hlavička vlastní jméno i všechny uzly a jména parametrů. */
void ast_function_header_free(AstFunctionHeader *header) {
  if (header == NULL) {
    return;
  }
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

/** Vytvoří prázdný příkaz zvoleného druhu; jeho data následně vyplní parser. */
AstStatement *ast_statement_new(AstStatementKind kind) {
  if (kind < AST_STMT_DECLARATION || kind > AST_STMT_WHILE) {
    return NULL;
  }
  // calloc nastaví ukazatele na NULL i před případným nedokončeným parsováním.
  AstStatement *statement = calloc(1, sizeof(*statement));
  if (statement != NULL) {
    statement->kind = kind;
  }
  return statement;
}

/** Prázdná funkce zatím nevlastní hlavičku ani příkazy těla. */
AstFunction *ast_function_new(void) { return calloc(1, sizeof(AstFunction)); }

/** Připojí samostatný příkaz na konec bloku a převezme jeho vlastnictví. */
ErrorCode ast_block_add_statement(AstBlock *block, AstStatement *statement) {
  if (block == NULL || statement == NULL || statement->next != NULL ||
      block->last_statement == statement) {
    return ERR_INTERNAL;
  }
  // První příkaz nastaví začátek seznamu, další se připojí za dosavadní konec.
  if (block->last_statement != NULL) {
    block->last_statement->next = statement;
  } else {
    block->statements = statement;
  }
  block->last_statement = statement;
  block->statement_count++;
  return ERR_OK;
}

/** Připojí funkci na konec programu v pořadí zdrojového souboru. */
ErrorCode ast_program_add_function(AstProgram *program, AstFunction *function) {
  if (program == NULL || function == NULL || function->next != NULL ||
      program->last_function == function) {
    return ERR_INTERNAL;
  }
  // Stejný postup jako u seznamu příkazů, zde však spojujeme celé funkce.
  if (program->last_function != NULL) {
    program->last_function->next = function;
  } else {
    program->functions = function;
  }
  program->last_function = function;
  program->function_count++;
  return ERR_OK;
}

/** Uvolní data vybraná kind a potom příkaz. Sousední next zde neuvolňujeme. */
void ast_statement_free(AstStatement *statement) {
  if (statement == NULL) {
    return;
  }
  switch (statement->kind) {
  case AST_STMT_DECLARATION:
    free(statement->as.declaration.name);
    ast_expr_free(statement->as.declaration.initializer);
    break;
  case AST_STMT_ASSIGNMENT:
    free(statement->as.assignment.name);
    ast_expr_free(statement->as.assignment.value);
    break;
  case AST_STMT_EXPRESSION:
    ast_expr_free(statement->as.expression);
    break;
  case AST_STMT_RETURN:
    ast_expr_free(statement->as.return_value);
    break;
  case AST_STMT_IF:
    ast_expr_free(statement->as.conditional.condition);
    ast_block_free(&statement->as.conditional.then_branch);
    ast_block_free(&statement->as.conditional.else_branch);
    break;
  case AST_STMT_WHILE:
    ast_expr_free(statement->as.loop.condition);
    ast_block_free(&statement->as.loop.body);
    break;
  }
  free(statement);
}

/** Projde příkazy jednoho bloku, uvolní je a resetuje blok na prázdný. */
void ast_block_free(AstBlock *block) {
  if (block == NULL) {
    return;
  }
  AstStatement *statement = block->statements;
  while (statement != NULL) {
    // next si uložíme před free, protože uvolněný příkaz už nesmíme číst.
    AstStatement *next = statement->next;
    ast_statement_free(statement);
    statement = next;
  }
  *block = (AstBlock){0};
}

/** Funkce vlastní svou hlavičku a tělo; sousední funkce uklízí program. */
void ast_function_free(AstFunction *function) {
  if (function == NULL) {
    return;
  }
  ast_function_header_free(&function->header);
  ast_block_free(&function->body);
  free(function);
}

/** Uklidí celý strom od funkcí přes jejich bloky až po jednotlivé výrazy. */
void ast_program_free(AstProgram *program) {
  if (program == NULL) {
    return;
  }
  AstFunction *function = program->functions;
  while (function != NULL) {
    // Funkce uvolní svůj blok; cyklus zde řeší pouze sousedy na stejné úrovni.
    AstFunction *next = function->next;
    ast_function_free(function);
    function = next;
  }
  *program = (AstProgram){0};
}
