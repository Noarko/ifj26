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
        // Test návestí: dve funkcie, v každej sa číslovanie začína od 1.
    CodeGen cg;
    cg_init(&cg, stdout);

    cg_set_function(&cg, "main");
    int id1 = cg_new_label_id(&cg);
    int id2 = cg_new_label_id(&cg);
    printf("JUMP ");
    cg_label_name(&cg, "while", id1, "start");
    printf("\nLABEL ");
    cg_label_name(&cg, "while", id2, "end");
    printf("\nLABEL ");
    cg_label_name(&cg, "while", id1, "start");
    printf("\nWRITE string@labels\\032OK\\010\n");

    cg_set_function(&cg, "fact");
    int id3 = cg_new_label_id(&cg);
    printf("LABEL ");
    cg_label_name(&cg, "if", id3, "else");
    printf("\n");
    return 0;
}