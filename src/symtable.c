/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: symtable.c
 * Popis: Tabulka symbolů (ADT, výškově vyvážený BVS).
 * Autoři: Lucia Lempochnerova (xlempol00)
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

//CREATE NODE - vytvorenie noveho uzla
TNode* CreateNode(TKey k, TData data){
    TNode *new = (TNode*)malloc(sizeof(TNode));

    if(new == NULL){ //kontrola alokacie
        return NULL;
    }
    
    new->key = malloc(strlen(k) + 1); //allokovanie miesta pre kluc (string)
    if(new->key == NULL){
        free(new);  //rovno uvolni novy uzol
        return NULL;
    }

    strcpy(new->key, k);
    new->data = data;
    new->left = NULL; //vytvaram novy, listovy, nema ukazatele na dalsi node
    new->right = NULL;
    new->height = 1;

    return new; //vraciam ukazatel na novy uzol
}

/* GET NODE HEIGHT - pomocna funkcia */
int GetNodeHeight(TNode* node){
    if(node == NULL){
        return 0;
    }
    return node->height;
}

/* BALANCE CHECK - pomocna funkcia */
int BalanceCheck(TNode* node){
    if(node == NULL){
        return 0;
    }
    return GetNodeHeight(node->right) - GetNodeHeight(node->left);
}

/* UPDATE HEIGHT - pomocna funkcia  */
void GetHeightUpdate(TNode *node){
    if(node == NULL){
        return;
    }

    int leftH = GetNodeHeight(node->left);
    int rightH = GetNodeHeight(node->right);

    if(leftH > rightH){
        node->height = leftH + 1;
    }else{
        node->height = rightH + 1;
    }
}

//Lava rotacia - pomocna funkcia
TNode* RotateL(TNode* root){
    TNode *newroot = root->right;
    root->right = newroot->left;
    newroot->left = root;

    GetHeightUpdate(root);
    GetHeightUpdate(newroot);

    return newroot;
}
//Prava rotacia - pomocna funkcia
TNode* RotateR(TNode* root){
    TNode *newroot = root->left;
    root->left = newroot->right;
    newroot->right = root;

    GetHeightUpdate(root);
    GetHeightUpdate(newroot);

    return newroot;
}

//INSERT NODE
TNode* InsertNode(TNode *root, TKey k, TData d, ErrorCode *error){
    if (root == NULL){
        TNode* node = CreateNode(k, d);
        if(node == NULL){
            *error = ERR_INTERNAL;
            return NULL;
        }
        return node;
    }

    if(strcmp(k, root->key) == 0){ //rovnaky kluc
        *error = ERR_REDEFINITION;
        return root;
    }

    if (strcmp(k, root->key) < 0){
        //vlozenie vysledku rekurzivneho volania do pomocnej premennej
        TNode *left = InsertNode(root->left, k, d, error);
        if(*error != ERR_OK){
            return root;
        }
        root->left = left; //aktualizacia po uspesnom vlozeni
    }else{
        if(strcmp(k, root->key) > 0){
            TNode *right = InsertNode(root->right, k, d, error);
            if(*error != ERR_OK){
                return root;
            }
            root->right = right;
        }
    }
    /*----aktualizacie vysky-----*/
    int leftH = GetNodeHeight(root->left);
    int rightH = GetNodeHeight(root->right);

    if(leftH > rightH){
        root->height = 1 + leftH;
    }else{
        root->height = 1 + rightH;
    }

    int bal = BalanceCheck(root);
    /*-----Rotacie-----*/
    //LL
    if(bal < -1 && BalanceCheck(root->left) <= 0){
        return RotateR(root);
    }
    //RR
    if(bal > 1 && BalanceCheck(root->right) >= 0){
        return RotateL(root);
    }
    //LR
    if(bal < -1 && BalanceCheck(root->left) > 0){
        root->left = RotateL(root->left);
        return RotateR(root);
    }
    //RL
    if(bal > 1 && BalanceCheck(root->right) < 0){
        root->right = RotateR(root->right);
        return RotateL(root);
    }
    return root;
}

//SEARCH 
TNode* SearchNode(TNode *root, TKey k){
    if(root == NULL){
        return NULL;
    }
    if(strcmp(root->key,k) == 0){
        return root;
    }

    if(strcmp(root->key,k) < 0){
        return SearchNode(root->right, k);
    }else{
        return SearchNode(root->left, k);
    }
}

/*Uvolnenie stromu*/
void FreeTree(TNode* root){
    if(root == NULL){
        return;
    }
    FreeTree(root->left);
    FreeTree(root->right);

    free(root->key);
    free(root);
}
/*----------------verejne funkcie---------------------*/
/*INICIALIZACIA JEDNEHO AVL*/
void Init_AVL(AVLTree* tree){
    tree->root = NULL;
}

/*INSERT*/
ErrorCode Insert_AVL(AVLTree* tree, TKey k, TData* data){
    if(tree == NULL || k == NULL || data == NULL){
        return ERR_INTERNAL;
    }
    ErrorCode error = ERR_OK;

    TNode* root = InsertNode(tree->root, k, *data, &error);
    if(error != ERR_OK){
        return error;
    }else{
        tree->root = root;
    }
    return ERR_OK;
}

/*SEARCH*/
TData* Search_AVL(AVLTree* tree, TKey k){
    if(tree == NULL || k == NULL){
        return NULL;
    }

    TNode* node = SearchNode(tree->root, k);
    if(node == NULL){ //ak neexistuje hladany ukazovatel vracia NULL
        return NULL;
    }
    return &node->data; //vraciam adresu dat najdeneho uzla
}

/*FREE TREE*/
void Free_AVL(AVLTree *tree){
    if(tree == NULL){
        return;
    }
    //funkcia rekurzivne uvoolni vsetky uzly
    FreeTree(tree->root);
    tree->root = NULL;
}
/*-------------------------SCOPE-------------------------------------------*/

void Scope_Init(ScopeStack *stack){
    if(stack == NULL){
        return;
    }
    stack->current = NULL;
}

ErrorCode Scope_Push(ScopeStack *stack){
    if(stack == NULL){
        return ERR_INTERNAL;
    }

    Scope* newscope = malloc(sizeof(Scope));

    if(newscope == NULL){
        return ERR_INTERNAL;
    }

    Init_AVL(&newscope->tree);

    newscope->upper = stack->current;
    stack->current = newscope;
    return ERR_OK;
}

void Scope_Pop(ScopeStack *stack){
    if(stack == NULL || stack->current == NULL){
        return;
    }

    Scope* act = stack->current;
    stack->current = act->upper;

    Free_AVL(&act->tree);
    free(act);
}

//Funkcia hlada identifikator v aktualnom aj nadradenych scopes
TData* Scope_Search(ScopeStack *stack, TKey k){
    if(stack == NULL || k == NULL){
        return NULL;
    }

    /*for prechadza aktualny a potom aj nadradene scopes*/
    for(Scope* tmp = stack->current; tmp != NULL; tmp = tmp->upper) {
        TData* data = Search_AVL(&tmp->tree, k);

        if(data != NULL){
            return data;
        }
    }
    return NULL;
}

TData* Scope_Search_current(ScopeStack *stack, TKey k){
    if(stack == NULL || stack->current == NULL || k == NULL){
        return NULL;
    }

    return Search_AVL(&stack->current->tree, k);
}

void Scope_Free(ScopeStack *stack){
    if(stack == NULL){
        return;
    }
    while(stack->current !=  NULL){
        Scope_Pop(stack);
    }
}