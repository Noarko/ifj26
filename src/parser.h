/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser.h
 * Popis: Veřejný vstup syntaktického analyzátoru základního IFJ26.
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "token.h"

/** Přečte celý program od prologu po EOF a vytvoří AST.
 *
 * next a context jsou zdroj tokenů, například scanner_next a &scanner.
 * out musí být prázdný: AstProgram program = {0}.
 *
 * Při úspěchu vrátí ERR_OK a out vlastní celý strom. Volající jej nakonec
 * uvolní pomocí ast_program_free. Při chybě se rozpracovaný strom uklidí
 * a out zůstane nezměněný. Parser nevlastní scanner ani vstupní FILE.
 *
 * Scanner dodává logické EOL, indentation a starts_logical_line. Fyzický LF
 * před ')' zachová v preceded_by_line_break kvůli koncové čárce. Výrazy
 * zpracuje expr_parse; typy, symboly a pravidla @main ověří až sémantika.
 */
ErrorCode parser_parse(TokenSource next, void *context, AstProgram *out);

#endif // PARSER_H
