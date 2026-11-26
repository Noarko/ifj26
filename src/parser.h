/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser.h
 * Popis: Veřejný vstup syntaktického analyzátoru IFJ26.
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 * AI (Codex), nemám přesný prompt, protože šlo o delší konverzaci o tom jak
 * logicky rozdělit parser a on mi ho pak rozdělil
 *
 * AI (Codex) - po celou dobu implementace jsem ho aktivně používal jako rádce,
 * vysvětlovače a pro review kódu
 */

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "token.h"

/** Přečte celý program od prologu po EOF a vytvoří AST.
 *
 * next a context jsou zdroj tokenů, například scanner_next a &scanner.
 * Výstupní program musí být inicializován na prázdný stav, například
 * pomocí AstProgram program = {0}.
 *
 * Při úspěchu vrátí ERR_OK a out vlastní celý strom. Volající jej nakonec
 * uvolní pomocí ast_program_free. Při chybě se rozpracovaný strom uklidí
 * a out zůstane nezměněný. Parser nevlastní scanner ani vstupní FILE.
 *
 * Pro odsazené bloky zdroj dodává logické EOL a údaje o začátku řádku
 * a odsazení. Příznak fyzického LF před uzavírací závorkou umožní
 * zkontrolovat koncovou čárku. Výrazy zpracuje precedenční analyzátor
 * nad stejným proudem. AST uchová skupiny parametrů a argumentů,
 * složené typové anotace i globální deklarace rozšíření.
 */
ErrorCode parser_parse(TokenSource next, void *context, AstProgram *out);

#endif // PARSER_H
