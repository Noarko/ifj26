/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: semantic.h
 * Popis: Sémantické kontroly a odvozování typů.
 * Autoři: Lucia Lempochnerova (xlempol00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef SEMANTIC_H
#define SEMANTIC_H
#include "ast.h"
#include "error.h"

/*hlavna funkcia, vstup program AST*/
ErrorCode SEMANTIC_analysis(AstProgram *program);

#endif // SEMANTIC_H
