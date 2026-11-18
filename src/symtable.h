/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: symtable.h
 * Popis: Tabulka symbolů (ADT, výškově vyvážený BVS).
 * Autoři: Lucia Lempochnerova (xlempol00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H
#include <stdbool.h>
#include "ast.h"

typedef struct tnode TNode;

typedef enum {
    VARIABLE,
    PARAMETER,
    FUNCTION
} Cathegory;

typedef struct tdata{
    Cathegory ctype; // kategoria (premenna, parameter, funkcia)
    AstType dtype;  //datovy typ
    bool changeable; // modifikovatelne ano/nie
} TData;

typedef char *TKey; //kluc pre SearchNode()

//struktura na uschovu ukazatela na konkretny strom (na root)






#endif // SYMTABLE_H
