/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: ast.c
 * Popis: Abstraktní syntaktický strom (vnitřní reprezentace).
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 * AI (Codex), prompt: "Přidej do AST NOT, AND a OR, ať expr projde překladem."
 * AI (Codex) - po celou dobu implementace jsem ho aktivně používal jako rádce,
 * vysvětlovače a pro review kódu
 */

#include "ast.h"

#include <stdlib.h>
#include <string.h>

/** Vytvoří nulovaný uzel. Typ později doplní sémantická analýza. */
AstExpr *ast_expr_new(AstExprKind kind) {
  AstExpr *expression = calloc(1, sizeof(*expression));
  if (expression != NULL) {
    expression->kind = kind;
    expression->type = AST_TYPE_UNSPECIFIED;
  }
  return expression;
}

/** Zkopíruje text do paměti s životností nezávislou na scanneru. */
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
  AstExpr *expression = ast_expr_new(AST_EXPR_INTEGER);
  if (expression != NULL) {
    expression->as.integer = value;
  }
  return expression;
}

/** Uloží hodnotu desetinného literálu. */
AstExpr *ast_expr_double(double value) {
  AstExpr *expression = ast_expr_new(AST_EXPR_DOUBLE);
  if (expression != NULL) {
    expression->as.decimal = value;
  }
  return expression;
}

/** Uloží hodnotu literálu true nebo false do uzlu Boolean. */
AstExpr *ast_expr_boolean(bool value) {
  AstExpr *expression = ast_expr_new(AST_EXPR_BOOLEAN);
  if (expression != NULL) {
    expression->as.boolean = value;
  }
  return expression;
}

/** Hodnotu () reprezentuje samotný druh uzlu AST_EXPR_UNIT. */
AstExpr *ast_expr_unit(void) { return ast_expr_new(AST_EXPR_UNIT); }

/** Společný konstruktor řetězce a identifikátoru s vlastní kopií textu. */
static AstExpr *text_expression(AstExprKind kind, const char *text) {
  if (text == NULL) {
    return NULL;
  }
  AstExpr *expression = ast_expr_new(kind);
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

/** Uloží jméno jako samostatný uzel pro pozdější vyhledání symbolu. */
AstExpr *ast_expr_identifier(const char *name) {
  return text_expression(AST_EXPR_IDENTIFIER, name);
}

/** Zkopíruje jméno volané funkce a připraví prázdný seznam argumentů. */
AstExpr *ast_expr_call(const char *name) {
  if (name == NULL) {
    return NULL;
  }
  AstExpr *expression = ast_expr_new(AST_EXPR_CALL);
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

/** Vytvoří uzel unární operace a při úspěchu převezme operand. */
AstExpr *ast_expr_unary(AstOperator op, AstExpr *operand) {
  if (operand == NULL || (op != AST_OP_NEGATE && op != AST_OP_NOT)) {
    return NULL;
  }
  AstExpr *expression = ast_expr_new(AST_EXPR_UNARY);
  if (expression != NULL) {
    expression->as.unary.op = op;
    expression->as.unary.operand = operand;
  }
  return expression;
}

/** Vytvoří binární operaci. Při úspěchu převezme dva různé podstromy. */
AstExpr *ast_expr_binary(AstOperator op, AstExpr *left, AstExpr *right) {
  if (left == NULL || right == NULL || left == right || op < AST_OP_ADD ||
      (op > AST_OP_OR && op != AST_OP_CONCAT)) {
    return NULL;
  }
  AstExpr *expression = ast_expr_new(AST_EXPR_BINARY);
  if (expression != NULL) {
    expression->as.binary.op = op;
    expression->as.binary.left = left;
    expression->as.binary.right = right;
  }
  return expression;
}

/** Připojí existující podstrom za poslední argument a zvýší celkový počet.
 * Počet položek v právě čtené skupině udržuje parser. */
ErrorCode ast_expr_call_add_argument(AstExpr *call, AstExpr *argument) {
  if (call == NULL ||
      (call->kind != AST_EXPR_CALL && call->kind != AST_EXPR_APPLY) ||
      argument == NULL || call == argument) {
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

/** Uvolní skupiny a jejich počty. Prvky vlastní plochý seznam. */
static void groups_free(AstListGroup *group) {
  while (group != NULL) {
    AstListGroup *next = group->next;
    free(group);
    group = next;
  }
}

/** Uvolní seznam výrazů i jejich podstromy. */
static void arguments_free(AstExprArgument *argument) {
  while (argument != NULL) {
    AstExprArgument *next = argument->next;
    ast_expr_free(argument->expression);
    free(argument);
    argument = next;
  }
}

/** Uvolní obě větve a podmínku. Samotnou strukturu vlastní rodič. */
static void conditional_free(AstConditional *conditional) {
  ast_expr_free(conditional->condition);
  ast_block_free(&conditional->then_branch);
  ast_block_free(&conditional->else_branch);
}

static void type_syntax_free(AstTypeSyntax *type);
static void parameters_free(AstParameter *parameter);

/** Uvolňuje rozpracované i úplné větve match. */
static void match_cases_free(AstMatchCase *branch) {
  while (branch != NULL) {
    AstMatchCase *next = branch->next;
    ast_expr_free(branch->literal);
    free(branch->name);
    type_syntax_free(branch->type);
    parameters_free(branch->bindings);
    ast_expr_free(branch->guard);
    ast_expr_free(branch->result);
    free(branch);
    branch = next;
  }
}

/** Uvolní úseky interpolace včetně vložených výrazů. */
static void interpolation_free(AstInterpolationPart *part) {
  while (part != NULL) {
    AstInterpolationPart *next = part->next;
    ast_expr_free(part->value);
    free(part);
    part = next;
  }
}

/** Uvolní vlastněná data a podstromy podle druhu výrazu, potom samotný uzel.
 * Přijímá také nulované části stromu po předčasném ukončení parseru. */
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
  case AST_EXPR_CALL:
  case AST_EXPR_APPLY:
    free(expression->as.call.name);
    arguments_free(expression->as.call.arguments);
    groups_free(expression->as.call.groups);
    ast_expr_free(expression->as.call.callee);
    break;
  case AST_EXPR_MEMBER:
    ast_expr_free(expression->as.member.receiver);
    free(expression->as.member.name);
    break;
  case AST_EXPR_IF:
    if (expression->as.conditional != NULL) {
      conditional_free(expression->as.conditional);
      free(expression->as.conditional);
    }
    break;
  case AST_EXPR_RANGE:
    ast_expr_free(expression->as.range.start);
    ast_expr_free(expression->as.range.end);
    ast_expr_free(expression->as.range.step);
    break;
  case AST_EXPR_INTERPOLATED:
    interpolation_free(expression->as.interpolation);
    break;
  case AST_EXPR_LAMBDA:
    if (expression->as.lambda != NULL) {
      parameters_free(expression->as.lambda->parameters);
      ast_block_free(&expression->as.lambda->body);
      free(expression->as.lambda);
    }
    break;
  case AST_EXPR_MATCH:
    ast_expr_free(expression->as.match.subject);
    match_cases_free(expression->as.match.cases);
    break;
  default:
    break;
  }
  free(expression);
}

/** Uvolní typ, jeho vnořené typy i případné sousedy. */
static void type_syntax_free(AstTypeSyntax *type) {
  while (type != NULL) {
    AstTypeSyntax *next = type->next;
    switch (type->kind) {
    case AST_TYPE_SYNTAX_PRIMITIVE:
      break;
    case AST_TYPE_SYNTAX_NAMED:
      free(type->as.name);
      break;
    case AST_TYPE_SYNTAX_LIST:
      type_syntax_free(type->as.element);
      break;
    case AST_TYPE_SYNTAX_FUNCTION:
      type_syntax_free(type->as.function.parameters);
      type_syntax_free(type->as.function.result);
      break;
    case AST_TYPE_SYNTAX_UNION:
      type_syntax_free(type->as.members.left);
      type_syntax_free(type->as.members.right);
      break;
    }
    free(type);
    type = next;
  }
}

/** Parametry vlastní své jméno a případnou složenou anotaci. */
static void parameters_free(AstParameter *parameter) {
  while (parameter != NULL) {
    AstParameter *next = parameter->next;
    free(parameter->name);
    type_syntax_free(parameter->type_syntax);
    free(parameter);
    parameter = next;
  }
}

/** Hlavička vlastní jméno, parametry a anotaci výsledku. */
void ast_function_header_free(AstFunctionHeader *header) {
  if (header == NULL) {
    return;
  }
  free(header->name);
  parameters_free(header->parameters);
  groups_free(header->parameter_groups);
  type_syntax_free(header->return_type_syntax);
  *header = (AstFunctionHeader){0};
}

/** Připraví prázdný příkaz zvoleného druhu pro postupné vyplnění. */
AstStatement *ast_statement_new(AstStatementKind kind) {
  if (kind < AST_STMT_DECLARATION || kind > AST_STMT_FOR) {
    return NULL;
  }
  // Nulovaný uzel lze bezpečně uvolnit i po chybě uprostřed příkazu.
  AstStatement *statement = calloc(1, sizeof(*statement));
  if (statement != NULL) {
    statement->kind = kind;
  }
  return statement;
}

/** Vytvoří funkci s prázdnou hlavičkou a tělem. */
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
    type_syntax_free(statement->as.declaration.type_syntax);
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
    conditional_free(&statement->as.conditional);
    break;
  case AST_STMT_WHILE:
    ast_expr_free(statement->as.loop.condition);
    ast_block_free(&statement->as.loop.body);
    break;
  case AST_STMT_FOR:
    free(statement->as.for_loop.variable);
    ast_expr_free(statement->as.for_loop.source);
    arguments_free(statement->as.for_loop.guards);
    ast_block_free(&statement->as.for_loop.body);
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

/** Uvolní hlavičku a tělo funkce. Propojený seznam prochází jeho vlastník. */
void ast_function_free(AstFunction *function) {
  if (function == NULL) {
    return;
  }
  ast_function_header_free(&function->header);
  ast_block_free(&function->body);
  free(function);
}

/** Uvolní funkce nebo metody v pořadí jejich seznamu. */
static void functions_free(AstFunction *function) {
  while (function != NULL) {
    AstFunction *next = function->next;
    ast_function_free(function);
    function = next;
  }
}

/** Uvolní deklaraci bez jejího souseda. */
static void top_level_free(AstTopLevel *declaration) {
  if (declaration == NULL)
    return;
  free(declaration->name);
  switch (declaration->kind) {
  case AST_TOP_TYPE_ALIAS:
    type_syntax_free(declaration->as.alias);
    break;
  case AST_TOP_CASE_CLASS:
    parameters_free(declaration->as.attributes);
    break;
  case AST_TOP_EXTENSION:
    parameters_free(declaration->as.extension.receiver);
    functions_free(declaration->as.extension.methods);
    break;
  }
  free(declaration);
}

/** Uklidí všechny funkce a deklarace programu. */
void ast_program_free(AstProgram *program) {
  if (program == NULL) {
    return;
  }
  functions_free(program->functions);
  AstTopLevel *declaration = program->declarations;
  while (declaration != NULL) {
    AstTopLevel *next = declaration->next;
    top_level_free(declaration);
    declaration = next;
  }
  *program = (AstProgram){0};
}
