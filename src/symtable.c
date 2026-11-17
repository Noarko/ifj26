/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: symtable.c
 * Popis: Tabulka symbolů (ADT, výškově vyvážený BVS).
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "symtable.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>

typedef struct tnode {
    TKey key;
    TData data;
    struct tnode *left;
    struct tnode *right;
    int height;
} TNode;

//ErrorCode error_function ??

//create node - vytvorenie noveho uzla
TNode* CreateNode(TKey k, TData data){
    TNode *new = (TNode*)malloc(sizeof(TNode));

    if(new == NULL){ //kontrola alokacie
        return ;
    }
    new->key = k; //nastavim pozadovane data a kluc
    new->data = data;
    new->left = NULL; //vytvaram novy, listovy, nema ukazatele na dalsi node
    new->right = NULL;
    new->height = 1;

    return new; //vraciam ukazatel na novy uzol
}

//insert node
//pozn. kluce niesu cisla ale retazce pouzitie strcmp()
TNode* InsertNode(TNode *root, TKey k, TData d, ErrorCode *error){
    if (root == NULL){
        return CreateNode(k, d); //nieje koren, vola sa CreateNode
    }

    if(strcmp(k, root->key) == 0){ //rovnaky kluc
        *error = ERR_REDEFINITION;
        return root;
    }

    if (strcmp(k, root->key) < 0){
        root->left = InsertNode(root->left, k, d);
    }else{
        if(strcmp(k, root->key) > 0){
            root->right = InsertNode(root->right, k, d);
        }else{
            root->data = d;
        }
    }
    return root;
}

//BALANCE CHECK

//
int NodeHeight(TNode* node){
    if(node == NULL){
        return 0;
    }
    return node->height;
}

//search
TNode* Search(TNode *root, TKey k){
    if(root == NULL){

    }
}

//BVSmin
//Get_hight
//insert uzol
//delete uzol

//rotacie kvoli vyvazenosti - prava lava
