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
#include "semantic_internal.h"
#include <stdlib.h>
#include <string.h>

/*potrebne deklaracie funkcii*/
ErrorCode check_result(FunctionInfo *info);

/*kontrola pravidiel @main*/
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
      if (fun->header.return_type != AST_TYPE_UNIT &&
          fun->header.return_type !=
              AST_TYPE_UNSPECIFIED) { // pravidlo navratovy typ Unit
        return ERR_TYPE;
      }

      if (fun->header.parameters != NULL) { // vstupna funkcia nema parametre
        return ERR_CALL;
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

// Kontrola tela funkcie, parametrov a odvodzenie navratoveho typu
ErrorCode FUN_analysis(FunctionInfo *info, Analysis *analysis) {
  if (info->checked) {
    return ERR_OK;
  }

  if (info->checking) {
    return ERR_TYPE;
  }

  AstFunction *fun = info->function;

  // Funkcia vidi globalny scope a svoje lokalne symboly
  ScopeStack local = {.current = analysis->global_scope};
  ScopeStack *stack = &local;

  // Vytvorenie lokalneho scope pre parametre
  ErrorCode error = Scope_Push(stack);
  if (error != ERR_OK) {
    return error;
  }

  info->checking = true;
  FunctionInfo *caller = analysis->current;
  analysis->current = info;

  // Kontrola a registracia parametrov
  for (AstParameter *param = fun->header.parameters; param != NULL;
       param = param->next) {

    if (param->name == NULL) {
      error = ERR_INTERNAL;
      break;
    }

    // Parametre musia mat platny datovy typ
    if (param->type == AST_TYPE_UNSPECIFIED ||
        param->type == AST_TYPE_BOOLEAN) {
      error = ERR_TYPE;
      break;
    }

    TData data = {0};
    data.ctype = PARAMETER;
    data.dtype = param->type;
    data.changeable = false;

    error = Scope_Insert(stack, param->name, data);

    if (error != ERR_OK) {
      break;
    }
  }

  // Kontrola tela funkcie
  if (error == ERR_OK) {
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

// AI (Codex): Hledáme cestu volání zpět k funkci bez anotace, i přes anotované
// funkce. AI (Codex): visited_from brání opakovanému průchodu stejnou funkcí
// pro daný začátek.
bool block_reaches(const AstBlock *block, Analysis *analysis,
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
    case AST_STMT_FOR:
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

ErrorCode queue_rename(Analysis *analysis, char **name) {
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
ErrorCode Functions_to_AVL(AstProgram *program, ScopeStack *stack,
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
    ErrorCode error = Scope_Insert(stack, fun->header.name, data);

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
FunctionInfo *find_function(Analysis *analysis, const char *name) {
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
AstType block_type(const AstBlock *block, bool *returns) {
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
ErrorCode check_result(FunctionInfo *info) {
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
