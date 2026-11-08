/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: codegen.h
 * Popis: Generátor cílového kódu IFJcode26.
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>

// Vypíše sa reťazec ako konštanta jazyka IFJcode26 (včetne prefixu "string@")
void cg_string(FILE *out, const char *str);
// Vypíše sa celé číslo ako konštanta jazyka IFJcode26 (včetne "int@" + číslo v
// desiatkovej sústave)
void cg_int(FILE *out, long long value);
// Vypíše sa desatinné číslo ako konštanta jazyka IFJcode26 (včetne "float@" +
// formát %a)
void cg_float(FILE *out, double value);
#endif // CODEGEN_H
