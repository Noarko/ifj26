/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: codegen_test.c
 * Popis: Unit testy generátoru kódu (výstup se ověřuje interpretem ic26int).
 * Autoři: Andrej Cakó (xcakoan00)
 *
 * AI: test napsán s Claude, prompt: "unit test pre cg_string – vypíš WRITE
 * pre reťazce s medzerou, #, \, tabulátorom a prázdny reťazec"
 */

#include <stdio.h>

#include "codegen.h"

/**
 * Vypíše program v IFJcode26, který otestuje cg_string.
 * Po spuštění v ic26int se musí vypsat původní řetězce.
 */
int main(void)
{
    printf(".IFJcode26\n");

    printf("WRITE ");
    cg_string(stdout, "Ahoj Svet!\n");
    printf("\n");

    printf("WRITE ");
    cg_string(stdout, "a#b\\c\n");
    printf("\n");

    printf("WRITE ");
    cg_string(stdout, "tab\there\n");
    printf("\n");

    printf("WRITE ");
    cg_string(stdout, "");
    printf("\n");

    printf("WRITE ");
    cg_int(stdout, 42);
    printf("\nWRITE string@\\010\n");

    printf("WRITE ");
    cg_int(stdout, -5);
    printf("\nWRITE string@\\010\n");

    printf("WRITE ");
    cg_float(stdout, 2.5);
    printf("\nWRITE string@\\010\n");

    printf("WRITE ");
    cg_float(stdout, -1.5);
    printf("\nWRITE string@\\010\n");
    return 0;
}