/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: semantic_internal.h
 * Popis: Sémantické kontroly a odvozování typů.
 * Autoři: Lucia Lempochnerova (xlempol00)
 *
 * Za pomoci AI (ChatGPT-6.2) pomoc pri rozdeleni funkcii pre citatelnost
 * promt: "Potrebujem pomoct rozdelit funkcie zo semantic.c kvoli lepsej
 * priehladnosti kodu k sebe logicky patriacich casti"
 */

#ifndef SEMANTIC_INTERNAL_H
#define SEMANTIC_INTERNAL_H

/* Interní rozhraní pouze mezi semantic.c a semantic_checks.c. */
#include "error.h"
#include "semantic.h"
#include "symtable.h"
#include <stdbool.h>
#include <stddef.h>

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

/* Funkce v semantic_checks.c používané z semantic.c. */
bool compatible(AstType expected, AstType actual);
ErrorCode VALUE_analysis(AstExpr *expr, ScopeStack *stack, Analysis *analysis);
ErrorCode EXPR_analysis(AstExpr *expr, ScopeStack *stack, Analysis *analysis);
ErrorCode STMT_analysis(AstStatement *statement, ScopeStack *stack,
                        Analysis *analysis);
ErrorCode BLOCK_analysis(AstBlock *block, ScopeStack *stack, Analysis *analysis,
                         bool nested);
const Builtin *find_builtin(const char *name);

/* Funkce v semantic.c používané z semantic_checks.c. */
ErrorCode FUN_analysis(FunctionInfo *info, Analysis *analysis);
FunctionInfo *find_function(Analysis *analysis, const char *name);
ErrorCode queue_rename(Analysis *analysis, char **name);

#endif /* SEMANTIC_INTERNAL_H */
