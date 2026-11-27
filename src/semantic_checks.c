/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: semantic_checks.c
 * Popis: Sémantické kontroly a odvozování typů.
 * Autoři: Lucia Lempochnerova (xlempol00)
 *
 * Za pomoci AI (ChatGPT-6.2) pomoc pri rozdeleni funkcii pre citatelnost
 * promt: "Potrebujem pomoct rozdelit funkcie zo semantic.c kvoli lepsej
 * priehladnosti kodu k sebe logicky patriacich casti"
 */

#include "semantic_internal.h"
#include <stdlib.h>
#include <string.h>

/*potrebne predom deklarovania funkcii*/
ErrorCode IDENTIF_analysis(AstExpr *expr, ScopeStack *stack);
ErrorCode UNARY_analysis(AstExpr *expr, ScopeStack *stack, Analysis *analysis);
ErrorCode BINARY_analysis(AstExpr *expr, ScopeStack *stack, Analysis *analysis);
ErrorCode IF_analysis(AstStatement *statement, ScopeStack *stack,
                      Analysis *analysis);
ErrorCode WHILE_analysis(AstStatement *statement, ScopeStack *stack,
                         Analysis *analysis);

bool compatible(AstType expected, AstType actual) {
  return expected == actual ||
         (expected == AST_TYPE_DOUBLE && actual == AST_TYPE_INT);
}

ErrorCode VALUE_analysis(AstExpr *expr, ScopeStack *stack, Analysis *analysis) {
  ErrorCode error = EXPR_analysis(expr, stack, analysis);

  return error == ERR_OK && expr->type == AST_TYPE_BOOLEAN ? ERR_TYPE : error;
}

// AI (Codex): Vestavěné funkce popíšeme stejným seznamem parametrů jako
// vlastní. AI (Codex): UNSPECIFIED v této tabulce znamená Any u print a toStr.
const Builtin *find_builtin(const char *name) {
  static AstParameter any = {.type = AST_TYPE_UNSPECIFIED};
  static AstParameter decimal = {.type = AST_TYPE_DOUBLE};
  static AstParameter integer = {.type = AST_TYPE_INT};
  static AstParameter string = {.type = AST_TYPE_STRING};
  static AstParameter pair = {.type = AST_TYPE_INT, .next = &integer};
  static AstParameter indexed = {.type = AST_TYPE_STRING, .next = &integer};
  static AstParameter range = {.type = AST_TYPE_STRING, .next = &pair};
  static const Builtin builtins[] = {
      {"print", AST_TYPE_UNIT, 1, &any},
      {"readLine", AST_TYPE_STRING, 0, NULL},
      {"readInt", AST_TYPE_INT, 0, NULL},
      {"readDouble", AST_TYPE_DOUBLE, 0, NULL},
      {"toStr", AST_TYPE_STRING, 1, &any},
      {"toInt", AST_TYPE_INT, 1, &decimal},
      {"strLength", AST_TYPE_INT, 1, &string},
      {"subStr", AST_TYPE_STRING, 3, &range},
      {"ord", AST_TYPE_INT, 2, &indexed},
      {"chr", AST_TYPE_STRING, 1, &integer},
  };
  for (size_t i = 0; i < sizeof builtins / sizeof *builtins; ++i) {
    if (strcmp(name, builtins[i].name) == 0) {
      return &builtins[i];
    }
  }
  return NULL;
}

// AI (Codex): Rozlišení cíle volání, kontrola argumentů a typ výsledku.
ErrorCode FUNCALL_analysis(AstExpr *expr, ScopeStack *stack,
                           Analysis *analysis) {
  if (expr == NULL || stack == NULL || expr->kind != AST_EXPR_CALL ||
      expr->as.call.name == NULL) {
    return ERR_INTERNAL;
  }

  // AI (Codex): Nejdřív hledáme v rozsazích. Vestavěnou funkci použijeme až při
  // chybějícím jménu.
  char *name = expr->as.call.name;
  TData *fun = Scope_Search(stack, name);
  const Builtin *builtin = fun == NULL ? find_builtin(name) : NULL;
  if ((fun == NULL && builtin == NULL) ||
      (fun != NULL && fun->ctype != FUNCTION)) {
    return ERR_UNDEFINED;
  }
  FunctionInfo *info = fun == NULL ? NULL : find_function(analysis, name);
  if (fun != NULL && info == NULL) {
    return ERR_INTERNAL;
  }
  if (builtin != NULL && expr->as.call.argument_count != builtin->count) {
    return ERR_CALL;
  }
  const AstParameter *param =
      builtin != NULL ? builtin->parameters : info->function->header.parameters;
  AstExprArgument *arg = expr->as.call.arguments;

  // AI (Codex): V obou případech procházíme seznam parametrů a argumentů
  // společně.
  while (param != NULL && arg != NULL) {
    if (arg->expression == NULL) {
      return ERR_INTERNAL;
    }

    ErrorCode error = VALUE_analysis(arg->expression, stack, analysis);

    if (error != ERR_OK) {
      return error;
    }

    AstType expected = param->type;
    AstType actual = arg->expression->type;

    /* Rovnake typy alebo povolena konverzia Int -> Double */
    if (!compatible(expected, actual) &&
        (builtin == NULL || expected != AST_TYPE_UNSPECIFIED)) {
      return ERR_CALL;
    }

    param = param->next;
    arg = arg->next;
  }

  /* Nespravny pocet argumentov */
  if (param != NULL || arg != NULL) {
    return ERR_CALL;
  }

  /* Nastavenie vysledneho typu volania */
  if (builtin != NULL) {
    expr->type = builtin->result;
    return ERR_OK;
  }
  // AI (Codex): U vlastní funkce bez anotace nejdřív odvodíme typ z jejího
  // těla.
  if (fun->dtype == AST_TYPE_UNSPECIFIED) {
    ErrorCode error = FUN_analysis(info, analysis);
    if (error != ERR_OK) {
      return error;
    }
  }

  expr->type = fun->dtype;
  // AI (Codex): Sem dojdou jen vlastní funkce. Přejmenujeme volání při kolizi.
  if (find_builtin(name) != NULL) {
    return queue_rename(analysis, &expr->as.call.name);
  }

  return ERR_OK;
}

// AI (Codex): Ověření explicitního návratu podle hlavičky funkce.
ErrorCode RETURN_analysis(AstStatement *statement, ScopeStack *stack,
                          Analysis *analysis) {
  if (statement == NULL || stack == NULL ||
      statement->kind != AST_STMT_RETURN) {
    return ERR_INTERNAL;
  }
  AstExpr *value = statement->as.return_value;
  AstType expected_type = analysis->current->function->header.return_type;
  // AI (Codex): Funkce s příkazem return musí mít návratový typ napsaný v
  // hlavičce.
  if (expected_type == AST_TYPE_UNSPECIFIED) {
    return ERR_TYPE;
  }

  // ked mame return bez hodnoty
  if (value == NULL) {
    return expected_type == AST_TYPE_UNIT ? ERR_OK : ERR_TYPE;
  }

  // skontrolujem vyraz za return
  ErrorCode error = VALUE_analysis(value, stack, analysis);

  if (error != ERR_OK) {
    return error;
  }

  // AI (Codex): U Unit se hodnota zahodí, ale výraz jsme museli zkontrolovat.
  if (expected_type != AST_TYPE_UNIT &&
      !compatible(expected_type, value->type)) {
    return ERR_TYPE;
  }
  return ERR_OK;
}

// AI (Codex): Kontrola bloku s rozsahem podle místa jeho použití.
ErrorCode BLOCK_analysis(AstBlock *block, ScopeStack *stack, Analysis *analysis,
                         bool nested) {
  if (block == NULL || stack == NULL) {
    return ERR_INTERNAL;
  }

  // AI (Codex): Vlastní rozsah dostane jen vnořený blok. Tělo funkce sdílí
  // rozsah s parametry.
  ErrorCode error = ERR_OK;
  if (nested) {
    error = Scope_Push(stack);
    if (error != ERR_OK) {
      return error;
    }
  }
  // cyklom prejdeme vsetky prikazy v AST bloku
  for (AstStatement *stmt = block->statements; stmt != NULL;
       stmt = stmt->next) {

    // AI (Codex): Kontrolujeme i příkazy za return, které se při běhu
    // neprovedou.
    error = STMT_analysis(stmt, stack, analysis);

    if (error != ERR_OK) {
      break;
    }
  }
  // musime uvolnovat aj pri chybe
  if (nested) {
    Scope_Pop(stack);
  }
  return error;
}

/*Kontrola typoov vyrazov*/
// AI (Codex): Typ zapisujeme do uzlu; platnost výsledku v daném kontextu řeší
// volající.
ErrorCode EXPR_analysis(AstExpr *expr, ScopeStack *stack, Analysis *analysis) {
  if (expr == NULL || stack == NULL) {
    return ERR_INTERNAL;
  }

  switch (expr->kind) {
  // INT
  case AST_EXPR_INTEGER:
    expr->type = AST_TYPE_INT;
    return ERR_OK;
  // DOUBLE
  case AST_EXPR_DOUBLE:
    expr->type = AST_TYPE_DOUBLE;
    return ERR_OK;
  // BOOLEAN
  case AST_EXPR_BOOLEAN:
    return ERR_SYNTAX; // Literal Boolean je rozsireni BOOLTHEN.
  // STRING
  case AST_EXPR_STRING:
    expr->type = AST_TYPE_STRING;
    return ERR_OK;
  // UNIT
  case AST_EXPR_UNIT:
    expr->type = AST_TYPE_UNIT;
    return ERR_OK;
  // ID
  case AST_EXPR_IDENTIFIER:
    return IDENTIF_analysis(expr, stack);
  // volanie vyrazov,funkcii,..
  case AST_EXPR_CALL:
    return FUNCALL_analysis(expr, stack, analysis);

  // unarne operatory
  case AST_EXPR_UNARY:
    return UNARY_analysis(expr, stack, analysis); // pridana pomocna funkcia
  // binarne operatory
  case AST_EXPR_BINARY:
    return BINARY_analysis(expr, stack, analysis); // pridana pomocna funkcia

  // v pripade zlyhania error internal
  default:
    return ERR_INTERNAL;
  }
}

// AI (Codex): Upravená kontrola inicializátoru, viditelnosti a konverze.
ErrorCode DECLAR_analysis(AstStatement *statement, ScopeStack *stack,
                          Analysis *analysis) {
  if (statement == NULL || stack == NULL) {
    return ERR_INTERNAL;
  }
  if (stack->current == NULL) {
    return ERR_INTERNAL;
  }
  if (statement->kind != AST_STMT_DECLARATION) {
    return ERR_INTERNAL;
  }

  char *name = statement->as.declaration.name;
  // init -> inicializacny typ
  AstExpr *init = statement->as.declaration.initializer;
  AstType declared = statement->as.declaration.declared_type;

  if (name == NULL || init == NULL) {
    return ERR_INTERNAL;
  }

  // AI (Codex): Inicializátor zkontrolujeme dřív, než jméno vložíme do rozsahu.
  // AI (Codex): Při zastínění tak může inicializátor ještě použít proměnnou
  // zvenku.
  ErrorCode error = VALUE_analysis(init, stack, analysis);
  if (error != ERR_OK) {
    return error;
  }

  // kontrola deklaracie tej istej premennej v aktualnom scope
  if (Scope_Search_current(stack, name) != NULL) {
    return ERR_REDEFINITION;
  }

  // overenie ked sa typ ma odvodit
  if (declared == AST_TYPE_UNSPECIFIED) {
    declared = init->type;
  }

  // kontrola ci su kompatibilne typy inicializacneho vyrazu a deklarovaneho
  if (!compatible(declared, init->type)) {
    return ERR_TYPE;
  }

  TData data = {0};

  // potrebne dodat este udaje premennej, aby sme ju mohli potom pridat do AVL
  data.ctype = VARIABLE;
  data.dtype = declared;
  data.changeable = statement->as.declaration.is_mutable;

  // mala by sa vracat hodnota ERR_OK ak sa podari vlozit premennu do AVL
  return Scope_Insert(stack, name, data);
}

// AI (Codex): Upravené ověření cíle přiřazení a kompatibility hodnoty.
ErrorCode ASSIGN_analysis(AstStatement *statement, ScopeStack *stack,
                          Analysis *analysis) {
  if (statement == NULL || stack == NULL) {
    return ERR_INTERNAL;
  }
  if (statement->kind != AST_STMT_ASSIGNMENT) {
    return ERR_INTERNAL;
  }

  // priradim nazov premennej a jej hodnotu vyrazu s AST
  char *name = statement->as.assignment.name;
  AstExpr *val = statement->as.assignment.value;

  // kontroly
  if (name == NULL || val == NULL) {
    return ERR_INTERNAL;
  }

  // vyhladam premennu v scopes ale aj nadradenych upper, data musia existovat
  TData *data = Scope_Search(stack, name);

  // AI (Codex): Do funkcí ani parametrů nelze přiřazovat. Chybějící jméno má
  // kód 3.
  if (data == NULL) {
    return find_builtin(name) != NULL ? ERR_IMMUTABLE : ERR_UNDEFINED;
  }

  // pripomienka ctype je Cathegory - preverujem ci najdene je premenna
  if (data->ctype != VARIABLE && data->ctype != PARAMETER) {
    return ERR_IMMUTABLE;
  }

  // kontrola ci je menitelna
  if (!(data->changeable) || data->ctype == PARAMETER) {
    return ERR_IMMUTABLE;
  }

  // AI (Codex): Typ proměnné se přiřazením nemění. Ověříme typ nové hodnoty.
  ErrorCode error = VALUE_analysis(val, stack, analysis);
  if (error != ERR_OK) {
    return error;
  }
  return compatible(data->dtype, val->type) ? ERR_OK : ERR_TYPE;
}

/*Kontrola identifikatorov, existencia*/
ErrorCode IDENTIF_analysis(AstExpr *expr, ScopeStack *stack) {
  if (expr == NULL || stack == NULL) {
    return ERR_INTERNAL;
  }

  if (expr->kind != AST_EXPR_IDENTIFIER) {
    return ERR_INTERNAL;
  }

  TData *id = Scope_Search(stack, expr->as.text); // vykonam hladanie v scope

  if (id == NULL) {
    return ERR_UNDEFINED;
  }
  // AI (Codex): Jméno funkce bez závorek neoznačuje hodnotu.
  if (id->ctype == FUNCTION) {
    return ERR_UNDEFINED;
  }

  AstType type = id->dtype;
  expr->type = type;

  return ERR_OK;
}

// AI (Codex): Předává kontext sémantiky odpovídající kontrole příkazu.
ErrorCode STMT_analysis(AstStatement *statement, ScopeStack *stack,
                        Analysis *analysis) {
  if (statement == NULL || stack == NULL) {
    return ERR_INTERNAL;
  }
  switch (statement->kind) {
  case AST_STMT_EXPRESSION:
    return VALUE_analysis(statement->as.expression, stack, analysis);

  case AST_STMT_DECLARATION:
    return DECLAR_analysis(statement, stack, analysis);

  case AST_STMT_ASSIGNMENT:
    return ASSIGN_analysis(statement, stack, analysis);

  case AST_STMT_RETURN:
    return RETURN_analysis(statement, stack, analysis);

  case AST_STMT_IF:
    return IF_analysis(statement, stack, analysis);

  case AST_STMT_WHILE:
    return WHILE_analysis(statement, stack, analysis);

  default:
    return ERR_INTERNAL;
  }
}

// AI (Codex): Kontrola podmínky a obou větví s oddělenými rozsahy.
ErrorCode IF_analysis(AstStatement *statement, ScopeStack *stack,
                      Analysis *analysis) {
  if (statement == NULL || statement->kind != AST_STMT_IF || stack == NULL) {
    return ERR_INTERNAL;
  }

  AstExpr *con = statement->as.conditional.condition;
  if (con == NULL) {
    return ERR_INTERNAL;
  }

  ErrorCode error = EXPR_analysis(con, stack, analysis);
  if (error != ERR_OK) {
    return error;
  }

  if (con->type != AST_TYPE_BOOLEAN) {
    return ERR_TYPE;
  }

  // AI (Codex): Každá větev má vlastní rozsah. Deklarace z první nepřejdou do
  // druhé.
  error = BLOCK_analysis(&statement->as.conditional.then_branch, stack,
                         analysis, true);
  if (error != ERR_OK) {
    return error;
  }

  // else_branch
  return BLOCK_analysis(&statement->as.conditional.else_branch, stack, analysis,
                        true);
}

// AI (Codex): Kontrola podmínky a těla cyklu ve vnořeném rozsahu.
ErrorCode WHILE_analysis(AstStatement *statement, ScopeStack *stack,
                         Analysis *analysis) {
  if (statement == NULL || stack == NULL || statement->kind != AST_STMT_WHILE) {
    return ERR_INTERNAL;
  }

  AstExpr *condition = statement->as.loop.condition;

  if (condition == NULL) {
    return ERR_INTERNAL;
  }

  // kontrola typu podmienky while, potrebujeme zistit ci je korektna semanticky
  ErrorCode error = EXPR_analysis(condition, stack, analysis);
  if (error != ERR_OK) {
    return error;
  }

  // podmienka sa musi vyhodnocovat ako boolean
  if (condition->type != AST_TYPE_BOOLEAN) {
    return ERR_TYPE;
  }

  // AI (Codex): Deklarace z těla while zůstávají uvnitř cyklu.
  return BLOCK_analysis(&statement->as.loop.body, stack, analysis, true);
}

/*je ciselny datovy typ?*/
bool is_numeric(AstType type) {
  return (type == AST_TYPE_INT || type == AST_TYPE_DOUBLE);
}

// AI (Codex): Ověří unární operátory základního jazyka.
ErrorCode UNARY_analysis(AstExpr *expr, ScopeStack *stack, Analysis *analysis) {
  if (expr == NULL || stack == NULL || expr->kind != AST_EXPR_UNARY) {
    return ERR_INTERNAL;
  }

  // AI (Codex): Logická negace patří do BOOLTHEN. Unární minus přijímá čísla.
  if (expr->as.unary.op == AST_OP_NOT) {
    return ERR_SYNTAX;
  }
  AstExpr *operand = expr->as.unary.operand;

  if (operand == NULL) {
    return ERR_INTERNAL;
  }

  ErrorCode error = VALUE_analysis(operand, stack, analysis);
  if (error != ERR_OK) {
    return error;
  }

  switch (expr->as.unary.op) {
  case AST_OP_NEGATE:
    if (!is_numeric(operand->type)) {
      return ERR_TYPE;
    }

    expr->type = operand->type;
    return ERR_OK;

  default:
    return ERR_INTERNAL;
  }
}

// AI (Codex): Ověří operandy a určí typ aritmetiky či porovnání.
ErrorCode BINARY_analysis(AstExpr *expr, ScopeStack *stack,
                          Analysis *analysis) {
  if (expr == NULL || stack == NULL || expr->kind != AST_EXPR_BINARY) {
    return ERR_INTERNAL;
  }

  AstExpr *left = expr->as.binary.left;
  AstExpr *right = expr->as.binary.right;

  if (left == NULL || right == NULL) {
    return ERR_INTERNAL;
  }

  AstOperator op = expr->as.binary.op;
  // AI (Codex): Základní IFJ26 dovoluje porovnání, složené podmínky patří do
  // BOOLTHEN.
  if (op == AST_OP_AND || op == AST_OP_OR) {
    return ERR_SYNTAX;
  }
  ErrorCode error = EXPR_analysis(left, stack, analysis);
  if (error != ERR_OK) {
    return error;
  }

  error = EXPR_analysis(right, stack, analysis);
  if (error != ERR_OK) {
    return error;
  }

  AstType left_type = left->type;
  AstType right_type = right->type;
  if (left_type == AST_TYPE_BOOLEAN || right_type == AST_TYPE_BOOLEAN) {
    // AI (Codex): Porovnání s výsledkem dalšího porovnání je zakázané řetězení.
    bool relation = op >= AST_OP_LESS && op <= AST_OP_NOT_EQUAL;
    return relation ? ERR_SYNTAX : ERR_TYPE;
  }
  bool numbers = is_numeric(left_type) && is_numeric(right_type);
  bool strings = left_type == AST_TYPE_STRING && right_type == AST_TYPE_STRING;

  switch (op) {
  case AST_OP_ADD:
  case AST_OP_SUBTRACT:
  case AST_OP_MULTIPLY:
  case AST_OP_DIVIDE:
    // AI (Codex): Dva řetězce lze spojit jen pomocí +. U čísel rozhoduje širší
    // typ.
    if (op == AST_OP_ADD && strings) {
      expr->type = AST_TYPE_STRING;
      return ERR_OK;
    }
    if (!numbers) {
      return ERR_TYPE;
    }

    expr->type = left_type == AST_TYPE_DOUBLE || right_type == AST_TYPE_DOUBLE
                     ? AST_TYPE_DOUBLE
                     : AST_TYPE_INT;
    return ERR_OK;

  case AST_OP_LESS:
  case AST_OP_LESS_EQUAL:
  case AST_OP_GREATER:
  case AST_OP_GREATER_EQUAL:
    // AI (Codex): Uspořádat lze dvojici čísel nebo dvojici řetězců.
    if (!numbers && !strings) {
      return ERR_TYPE;
    }

    expr->type = AST_TYPE_BOOLEAN;
    return ERR_OK;

  case AST_OP_EQUAL:
  case AST_OP_NOT_EQUAL:
    // AI (Codex): Rovnost připouští stejný typ nebo smíšenou dvojici čísel.
    if (left_type != right_type && !numbers) {
      return ERR_TYPE;
    }

    expr->type = AST_TYPE_BOOLEAN;
    return ERR_OK;

  default:
    return ERR_INTERNAL;
  }
}