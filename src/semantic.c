/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: semantic.c
 * Popis: Sémantické kontroly a odvozování typů.
 * Autoři: Lucia Lempochnerova (xlempol00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "semantic.h"
#include "error.h"
#include "symtable.h"
#include <stdlib.h>
#include <string.h>

// AI (Codex), prompt: "Minimalne oprav jen semantic.c pro zakladni IFJ26."
// AI (Codex): Pomocné záznamy pro typovou kontrolu, rekurzi a přejmenování.
typedef struct FunctionInfo {
  AstFunction *function;
  TData *symbol; // AI (Codex): Symbol v globálním rozsahu drží i odvozený typ.
  bool checking; // AI (Codex): Tělo právě kontrolujeme při odvozování typu.
  bool checked; // AI (Codex): Tělo už prošlo kontrolou a typ je známý.
  const struct FunctionInfo *visited_from; // AI (Codex): Pro který začátek
                                           // hledání už byla funkce projita.
} FunctionInfo;

// AI (Codex), prompt: "Přejmenuj kolidující vlastní funkce v sémantice."
typedef struct PendingRename {
  char **name;
  char *replacement;
  struct PendingRename *next;
} PendingRename;

typedef struct {
  Scope *global_scope;
  FunctionInfo *functions;
  size_t count;
  FunctionInfo *current; // AI (Codex): Funkce, jejíž anotaci ověřujeme při
                         // příkazu return.
  PendingRename *renames;
} Analysis;

typedef struct {
  const char *name;
  AstType result;
  size_t count;
  const AstParameter *parameters;
} Builtin;

// AI (Codex): Prototypy doplněné pro předávání kontextu mezi kontrolami.
ErrorCode IDENTIF_analysis(AstExpr *expr, ScopeStack *stack);
ErrorCode FUNCALL_analysis(AstExpr *expr, ScopeStack *stack,
                           Analysis *analysis);
ErrorCode EXPR_analysis(AstExpr *expr, ScopeStack *stack, Analysis *analysis);
// BINARY a UNARY a is_numeric implementacia na konci suboru
ErrorCode UNARY_analysis(AstExpr *expr, ScopeStack *stack, Analysis *analysis);
ErrorCode BINARY_analysis(AstExpr *expr, ScopeStack *stack, Analysis *analysis);
bool is_numeric(AstType type);
static ErrorCode FUN_analysis(FunctionInfo *info, Analysis *analysis);
static ErrorCode BLOCK_analysis(AstBlock *block, ScopeStack *stack,
                                Analysis *analysis, bool nested);
static ErrorCode IF_analysis(AstStatement *statement, ScopeStack *stack,
                             Analysis *analysis);
static ErrorCode WHILE_analysis(AstStatement *statement, ScopeStack *stack,
                                Analysis *analysis);
static ErrorCode RETURN_analysis(AstStatement *statement, ScopeStack *stack,
                                 Analysis *analysis);
static const Builtin *find_builtin(const char *name);

// AI (Codex): Jediná implicitní konverze je Int -> Double.
static bool compatible(AstType expected, AstType actual) {
  return expected == actual ||
         (expected == AST_TYPE_DOUBLE && actual == AST_TYPE_INT);
}

// AI (Codex): Boolean je v základu dostupný jen v podmínce.
static ErrorCode VALUE_analysis(AstExpr *expr, ScopeStack *stack,
                                Analysis *analysis) {
  ErrorCode error = EXPR_analysis(expr, stack, analysis);
  return error == ERR_OK && expr->type == AST_TYPE_BOOLEAN ? ERR_TYPE : error;
}

/*kontrola pravidiel @main*/
// AI (Codex): Chybějící anotaci lze doplnit z těla. Výsledný Unit ověříme až po
// odvození.
ErrorCode MAIN_analysis(AstProgram *program) {
  if (program == NULL) {
    return ERR_INTERNAL;
  }
  int cntM = 0; // pocitadlo na main

  /*prechadzanie funkcii, narazi na main zvysi counter, kontrola vlastnosti
   * current funkcie*/
  for (AstFunction *fun = program->functions; fun != NULL; fun = fun->next) {
    if (fun->header.is_main == true) {
      cntM++;
      if (fun->header.parameters != NULL) { // vstupna funkcia nema parametre
        return ERR_CALL;
      }
      if (fun->header.return_type != AST_TYPE_UNIT &&
          fun->header.return_type != AST_TYPE_UNSPECIFIED) {
        return ERR_TYPE;
      }
    }
  }
  if (cntM == 0) {
    return ERR_UNDEFINED; // 3
  } else if (cntM > 1) {
    return ERR_REDEFINITION; // 4
  } else {
    // main je len jedno
    return ERR_OK;
  }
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
  return Insert_AVL(&stack->current->tree, name, &data);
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
static ErrorCode IF_analysis(AstStatement *statement, ScopeStack *stack,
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
static ErrorCode WHILE_analysis(AstStatement *statement, ScopeStack *stack,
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

// AI (Codex): Připraví jméno, ale AST přepíšeme až po úspěšné kontrole.
static ErrorCode queue_rename(Analysis *analysis, char **name) {
  PendingRename *item = malloc(sizeof *item);
  if (item == NULL) {
    return ERR_INTERNAL;
  }
  // AI (Codex): Názvy pocházejí z tabulky vestavěných funkcí a jsou krátké.
  size_t bytes = strlen(*name) + 1;
  item->replacement = malloc(bytes + 1);
  if (item->replacement == NULL) {
    free(item);
    return ERR_INTERNAL;
  }
  // AI (Codex): Znak $ je platný v IFJcode26, ve zdrojovém identifikátoru není.
  item->replacement[0] = '$';
  memcpy(item->replacement + 1, *name, bytes);
  item->name = name;
  item->next = analysis->renames;
  analysis->renames = item;
  return ERR_OK;
}

// AI (Codex): Registrujeme všechna jména před kontrolou těl, aby šlo volat
// dopředu.
static ErrorCode Functions_to_AVL(AstProgram *program, ScopeStack *stack,
                                  Analysis *analysis) {
  if (program == NULL || stack == NULL || stack->current == NULL) {
    return ERR_INTERNAL;
  }

  // prechadzanie vsetkych funkcii programu
  size_t index = 0;
  for (AstFunction *fun = program->functions; fun != NULL; fun = fun->next) {

    if (index >= analysis->count || fun->header.name == NULL) {
      return ERR_INTERNAL;
    }

    // priprava udajov o funkcii pre vkladanie do AVL
    TData data = {0};

    data.ctype = FUNCTION;
    data.dtype = fun->header.return_type;
    data.changeable = false;

    // AI (Codex): Duplicitní jméno odhalí tabulka přímo při vložení.
    ErrorCode error =
        Insert_AVL(&stack->current->tree, fun->header.name, &data);

    if (error != ERR_OK) {
      return error;
    }
    FunctionInfo *info = &analysis->functions[index++];
    info->function = fun;
    info->symbol = Scope_Search_current(stack, fun->header.name);
    if (find_builtin(fun->header.name) != NULL) {
      error = queue_rename(analysis, &fun->header.name);
      if (error != ERR_OK) {
        return error;
      }
    }
  }

  return index == analysis->count ? ERR_OK : ERR_INTERNAL;
}

// AI (Codex): Dohledá hlavičku a stav analýzy uživatelské funkce.
static FunctionInfo *find_function(Analysis *analysis, const char *name) {
  for (size_t i = 0; i < analysis->count; ++i) {
    if (strcmp(analysis->functions[i].function->header.name, name) == 0) {
      return &analysis->functions[i];
    }
  }
  return NULL;
}

// AI (Codex): Výsledek těla určuje poslední příkaz bloku. U if posoudíme konce
// obou větví. AI (Codex): Příznak returns říká, že koncový příkaz či obě větve
// končí návratem.
static AstType block_type(const AstBlock *block, bool *returns) {
  *returns = false;
  const AstStatement *last = block->last_statement;
  if (last == NULL) {
    return AST_TYPE_UNIT;
  }
  switch (last->kind) {
  case AST_STMT_EXPRESSION:
    return last->as.expression->type;
  case AST_STMT_RETURN:
    *returns = true;
    return AST_TYPE_UNSPECIFIED;
  case AST_STMT_IF: {
    bool then_returns, else_returns;
    AstType then_type =
        block_type(&last->as.conditional.then_branch, &then_returns);
    AstType else_type =
        block_type(&last->as.conditional.else_branch, &else_returns);
    *returns = then_returns && else_returns;
    return then_type == AST_TYPE_UNIT && else_type == AST_TYPE_UNIT
               ? AST_TYPE_UNIT
               : AST_TYPE_UNSPECIFIED;
  }
  default:
    return AST_TYPE_UNIT; // Deklarace, prirazeni a while.
  }
}

// AI (Codex): Odvodí chybějící typ, nebo ověří soulad výsledku s anotací.
static ErrorCode check_result(FunctionInfo *info) {
  AstType expected = info->function->header.return_type;
  bool returns;
  AstType actual = block_type(&info->function->body, &returns);
  if (expected == AST_TYPE_UNSPECIFIED) {
    info->symbol->dtype = actual; // Puvodni anotace v AST se nemeni.
    return actual == AST_TYPE_UNSPECIFIED ? ERR_TYPE : ERR_OK;
  }
  // AI (Codex): Explicitní Unit zahodí hodnotu; koncový return už byl
  // zkontrolován.
  return expected == AST_TYPE_UNIT || returns || compatible(expected, actual)
             ? ERR_OK
             : ERR_TYPE;
}

// AI (Codex): Kontrola těla s parametry a odvození výsledného typu.
static ErrorCode FUN_analysis(FunctionInfo *info, Analysis *analysis) {
  if (info->checked) {
    return ERR_OK;
  }
  if (info->checking) {
    return ERR_TYPE; // Odvozeni typu narazilo na stejnou funkci.
  }
  AstFunction *fun = info->function;
  // AI (Codex): Volaná funkce vidí globální jména a své lokální symboly.
  ScopeStack local = {.current = analysis->global_scope};
  ScopeStack *stack = &local;

  /* Vytvorenie lokalneho scope pre parametre */
  ErrorCode error = Scope_Push(stack);
  if (error != ERR_OK) {
    return error;
  }

  // AI (Codex): Při odvozování typu můžeme vstoupit do další funkce a vrátit se
  // sem.
  info->checking = true;
  FunctionInfo *caller = analysis->current;
  analysis->current = info;
  /* Kontrola a registracia parametrov */
  for (AstParameter *param = fun->header.parameters; param != NULL;
       param = param->next) {

    if (param->name == NULL) {
      error = ERR_INTERNAL;
      break;
    }

    /* Parametre musia mat platny datovy typ */
    if (param->type == AST_TYPE_UNSPECIFIED ||
        param->type == AST_TYPE_BOOLEAN) {
      error = ERR_TYPE;
      break;
    }

    /* Priprava udajov parametra */
    TData data = {0};
    data.ctype = PARAMETER;
    data.dtype = param->type;
    data.changeable = false;

    // AI (Codex): Vložení parametru zároveň odhalí opakované jméno.
    error = Insert_AVL(&stack->current->tree, param->name, &data);

    if (error != ERR_OK) {
      break;
    }
  }

  /* Kontrola tela funkcie */
  if (error == ERR_OK) {
    // Parametry patri do stejneho rozsahu jako telo funkce.
    error = BLOCK_analysis(&fun->body, stack, analysis, false);
  }

  /* Uvolnenie scope parametrov aj pri chybe */
  Scope_Pop(stack);
  analysis->current = caller;
  info->checking = false;
  if (error == ERR_OK) {
    error = check_result(info);
  }
  info->checked = error == ERR_OK;
  return error;
}

// AI (Codex): Vestavěné funkce popíšeme stejným seznamem parametrů jako
// vlastní. AI (Codex): UNSPECIFIED v této tabulce znamená Any u print a toStr.
static const Builtin *find_builtin(const char *name) {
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
static ErrorCode RETURN_analysis(AstStatement *statement, ScopeStack *stack,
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
static ErrorCode BLOCK_analysis(AstBlock *block, ScopeStack *stack,
                                Analysis *analysis, bool nested) {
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

// AI (Codex): Hledáme cestu volání zpět k funkci bez anotace, i přes anotované
// funkce. AI (Codex): visited_from brání opakovanému průchodu stejnou funkcí
// pro daný začátek.
static bool block_reaches(const AstBlock *block, Analysis *analysis,
                          const FunctionInfo *target) {
  for (const AstStatement *stmt = block->statements; stmt != NULL;
       stmt = stmt->next) {
    const AstExpr *expr = NULL;
    switch (stmt->kind) {
    case AST_STMT_EXPRESSION:
      expr = stmt->as.expression;
      break;
    case AST_STMT_DECLARATION:
      expr = stmt->as.declaration.initializer;
      break;
    case AST_STMT_ASSIGNMENT:
      expr = stmt->as.assignment.value;
      break;
    case AST_STMT_RETURN:
      expr = stmt->as.return_value;
      break;
    case AST_STMT_IF:
      if (block_reaches(&stmt->as.conditional.then_branch, analysis, target) ||
          block_reaches(&stmt->as.conditional.else_branch, analysis, target)) {
        return true;
      }
      break;
    case AST_STMT_WHILE:
      if (block_reaches(&stmt->as.loop.body, analysis, target)) {
        return true;
      }
      break;
    }
    // V zakladu muze byt volani jen cele RHS nebo cely prikaz.
    if (expr == NULL || expr->kind != AST_EXPR_CALL) {
      continue;
    }
    FunctionInfo *callee = find_function(analysis, expr->as.call.name);
    if (callee == NULL) {
      continue; // Vestavena funkce.
    }
    if (callee == target) {
      return true;
    }
    if (callee->visited_from != target) {
      callee->visited_from = target;
      if (block_reaches(&callee->function->body, analysis, target)) {
        return true;
      }
    }
  }
  return false;
}

// AI (Codex): Registrace jmen, kontrola těl, rekurze a přejmenování.
ErrorCode SEMANTIC_analysis(AstProgram *program) {
  if (program == NULL) {
    return ERR_INTERNAL;
  }

  ErrorCode error = MAIN_analysis(program);
  if (error != ERR_OK) {
    return error;
  }
  Analysis analysis = {.count = program->function_count};
  analysis.functions = calloc(analysis.count, sizeof *analysis.functions);
  if (analysis.functions == NULL) {
    return ERR_INTERNAL;
  }

  /* Inicializacia zasobnika scopes */
  ScopeStack stack;
  Scope_Init(&stack);

  /* Vytvorenie globalneho scope */
  error = Scope_Push(&stack);
  if (error == ERR_OK) {
    analysis.global_scope = stack.current;
    error = Functions_to_AVL(program, &stack, &analysis);
  }

  /* Semanticka kontrola tiel vsetkych funkcii */
  for (size_t i = 0; error == ERR_OK && i < analysis.count; ++i) {
    error = FUN_analysis(&analysis.functions[i], &analysis);
  }
  // AI (Codex): Po kontrole všech těl známe typ main a můžeme projít celý
  // řetězec volání.
  for (size_t i = 0; error == ERR_OK && i < analysis.count; ++i) {
    FunctionInfo *info = &analysis.functions[i];
    if (info->function->header.is_main &&
        info->symbol->dtype != AST_TYPE_UNIT) {
      error = ERR_TYPE;
    } else if (info->function->header.return_type == AST_TYPE_UNSPECIFIED &&
               block_reaches(&info->function->body, &analysis, info)) {
      error = ERR_TYPE;
    }
  }

  // AI (Codex): Definice a volání přepíšeme společně až po kontrole rekurze.
  while (analysis.renames != NULL) {
    PendingRename *item = analysis.renames;
    analysis.renames = item->next;
    if (error == ERR_OK) {
      free(*item->name);
      *item->name = item->replacement;
    } else {
      free(item->replacement);
    }
    free(item);
  }
  /* Uvolnenie vsetkych scopes vratane globalneho */
  Scope_Free(&stack);
  free(analysis.functions);

  return error;
}

/*-------------------------------------------------------------------------------------------------*/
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
