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
#include "ast.h"
#include "error.h"
#include <stdbool.h>

typedef struct tnode TNode;

typedef enum { VARIABLE, PARAMETER, FUNCTION } Cathegory;

typedef struct tdata {
  Cathegory ctype; // kategoria (premenna, parameter, funkcia)
  AstType dtype;   // datovy typ
  bool changeable; // modifikovatelne ano/nie
  const AstFunctionHeader *function_header;
} TData;

typedef char *TKey; // kluc

/*struktura pre konkretny AVL*/
typedef struct {
  TNode *root;
} AVLTree;

/*struktura pre konkretny SCOPE*/
typedef struct Scope {
  AVLTree tree;
  struct Scope *upper; // ukazatel na nadradeny scope
} Scope;

typedef struct {
  Scope *current; // ukazatel na aktivny scope
} ScopeStack;

/*---------------------------------------------------------*/
/*inicializacia prazdneho AVL stromu*/
void Init_AVL(AVLTree *tree);

/*Funkcia pre volanie internej funkcie InsertNode()*/
ErrorCode Insert_AVL(AVLTree *tree, TKey k, TData *data);

/*Funkcia pre volanie internej funkcie SearchNode()*/
TData *Search_AVL(AVLTree *tree, TKey k);

/*Funkcia pre volanie internej funkcie FreeTree()*/
void Free_AVL(AVLTree *tree);

/*-----------------------------------------------------------*/
/*Inicializovanie scope*/
void Scope_Init(ScopeStack *stack);

/*Funkcia vytvori novy scope*/
ErrorCode Scope_Push(ScopeStack *stack);

/*Funkcia ukonci aktualny scope*/
void Scope_Pop(ScopeStack *stack);

/*Funkcia na hladanie vo vsetkych scopes*/
TData *Scope_Search(ScopeStack *stack, TKey k);

/*Funkcia na hladanie v aktualnom scope*/
TData *Scope_Search_current(ScopeStack *stack, TKey k);

/*Uvolnenie scope*/
void Scope_Free(ScopeStack *stack);

#endif // SYMTABLE_H
