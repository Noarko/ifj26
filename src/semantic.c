/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: semantic.c
 * Popis: Sémantické kontroly a odvozování typů.
 * Autoři: Lucia Lempochnerova (xlempol00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include <string.h>
#include "semantic.h"
#include "symtable.h"
#include "error.h"


/*potrebne pomocne funkcie deklaracie, lebo poradie nemam spravne*/
ErrorCode IDENTIF_analysis(AstExpr *expr, ScopeStack *stack);
ErrorCode FUNCALL_analysis(AstExpr *expr, ScopeStack *stack);
ErrorCode EXPR_analysis(AstExpr *expr, ScopeStack *stack);
//BINARY a UNARY a is_numeric implementacia na konci suboru
ErrorCode UNARY_analysis(AstExpr *expr, ScopeStack *stack);
ErrorCode BINARY_analysis(AstExpr *expr, ScopeStack *stack);
bool is_numeric(AstType type);

/*kontrola pravidiel @main*/
/*pozn. spracovanie AST_TYPE_UNSPECIFIED ??*/
ErrorCode MAIN_analysis(AstProgram* program){
    if(program == NULL){
        return ERR_INTERNAL;
    }
    int cntM = 0; //pocitadlo na main
    
    /*prechadzanie funkcii, narazi na main zvysi counter, kontrola vlastnosti current funkcie*/
    for(AstFunction* fun = program->functions; fun != NULL; fun = fun->next){
        if(fun->header.is_main == true){
            cntM++;
            if(fun->header.return_type != AST_TYPE_UNIT){ //pravidlo navratovy typ Unit
                return ERR_TYPE;
            }

            if(fun->header.parameters != NULL){ //vstupna funkcia nema parametre
                return ERR_CALL;
            }
        }

    }
    if(cntM == 0){
        return ERR_UNDEFINED; //3
    }else if(cntM > 1){
        return ERR_REDEFINITION; //4
    }else{
        //main je len jedno
        return ERR_OK;
    }
}

/*Kontrola typoov vyrazov*/
ErrorCode EXPR_analysis(AstExpr* expr, ScopeStack* stack){
    if(expr == NULL || stack == NULL){
        return ERR_INTERNAL;
    }

    switch(expr->kind){
        //INT
        case AST_EXPR_INTEGER:
            expr->type = AST_TYPE_INT;
            return ERR_OK;
        //DOUBLE
        case AST_EXPR_DOUBLE:
            expr->type = AST_TYPE_DOUBLE;
            return ERR_OK;
        //BOOLEAN
        case AST_EXPR_BOOLEAN:
            expr->type = AST_TYPE_BOOLEAN;
            return ERR_OK;
        //STRING
        case AST_EXPR_STRING:
            expr->type = AST_TYPE_STRING;
            return ERR_OK;
        //UNIT
        case AST_EXPR_UNIT:
            expr->type = AST_TYPE_UNIT;
            return ERR_OK;
        //ID
        case AST_EXPR_IDENTIFIER:
            return IDENTIF_analysis(expr, stack);
        //volanie vyrazov,funkcii,..
        case AST_EXPR_CALL:
            return FUNCALL_analysis(expr, stack);
        
        //unarne operatory
        case AST_EXPR_UNARY:
            return UNARY_analysis(expr, stack); //pridana pomocna funkcia
        //binarne operatory
        case AST_EXPR_BINARY:
            return BINARY_analysis(expr, stack); //pridana pomocna funkcia

        //v pripade zlyhania error internal
        default:
            return ERR_INTERNAL;
        }
}

/*Kontrola deklaracie premennych*/
ErrorCode DECLAR_analysis(AstStatement *statement, ScopeStack* stack){
    if(statement == NULL || stack == NULL){
        return ERR_INTERNAL;
    }
    if(stack->current == NULL){
        return ERR_INTERNAL;
    }
    if(statement->kind != AST_STMT_DECLARATION){
        return ERR_INTERNAL;
    }

    char* name = statement->as.declaration.name;
    //init -> inicializacny typ
    AstExpr* init =statement->as.declaration.initializer;
    AstType declared = statement->as.declaration.declared_type;

    if(name == NULL || init == NULL){
        return ERR_INTERNAL;
    }

    //zistenie typu vyrazu init cez volanie analyzy vyrazov, treba doplnit EXPR je nacata
    ErrorCode error = EXPR_analysis(init, stack);
    if(error != ERR_OK){
        return error;
    }

    //kontrola deklaracie tej istej premennej v aktualnom scope
    if(Scope_Search_current(stack, name) != NULL){
        return ERR_REDEFINITION;
    }

    //overenie ked sa typ ma odvodit
    if (declared == AST_TYPE_UNSPECIFIED){
        declared = init->type;
    }

    //kontrola ci su kompatibilne typy inicializacneho vyrazu a deklarovaneho
    if(init->type != declared){
        return ERR_TYPE;
    }

    TData data = {0};

    //potrebne dodat este udaje premennej, aby sme ju mohli potom pridat do AVL
    data.ctype = VARIABLE;
    data.dtype = declared;
    data.changeable = statement->as.declaration.is_mutable;

    //mala by sa vracat hodnota ERR_OK ak sa podari vlozit premennu do AVL
    return Insert_AVL(&stack->current->tree, name, &data);
}

/*Kontrola priradenia hodnoty do premennej, menitelnost a typ*/
ErrorCode ASSIGN_analysis(AstStatement* statement, ScopeStack* stack){
    if(statement == NULL || stack == NULL){
        return ERR_INTERNAL;
    }
    if(statement->kind != AST_STMT_ASSIGNMENT){
        return ERR_INTERNAL;
    }

    //priradim nazov premennej a jej hodnotu vyrazu s AST
    char* name = statement->as.assignment.name;
    AstExpr* val = statement->as.assignment.value;

    //kontroly
    if(name == NULL || val == NULL){
        return ERR_INTERNAL;
    }

    //vyhladam premennu v scopes ale aj nadradenych upper, data musia existovat
    TData* data = Scope_Search(stack, name);

    if(data == NULL){
        return ERR_UNDEFINED;
    }

    //pripomienka ctype je Cathegory - preverujem ci najdene je premenna
    if(data->ctype != VARIABLE && data->ctype != PARAMETER){
        return ERR_TYPE;
    }

    //kontrola ci je menitelna
    if(!(data->changeable) || data->ctype == PARAMETER){
        return ERR_IMMUTABLE;
    }

    //cez EXPR_analysis kontrolujem pravu stranu priradenia a zistujem jej navratovy typ
    ErrorCode error = EXPR_analysis(val, stack);
    if( error != ERR_OK){
        return error;
    } else {
        //skontrolujem ci su vyrazy typovo kompatibilne len vpripade ak je error = ERR_OK
        if(data->dtype != val->type){
            return ERR_TYPE;
        }
    }
    //typova konverzia??

    return ERR_OK;
}

/*Kontrola identifikatorov, existencia*/
ErrorCode IDENTIF_analysis(AstExpr* expr, ScopeStack* stack){
    if (expr == NULL || stack == NULL){
        return ERR_INTERNAL;
    }

    if(expr->kind != AST_EXPR_IDENTIFIER){
        return ERR_INTERNAL;
    }

    TData* id = Scope_Search(stack, expr->as.text); //vykonam hladanie v scope

    if(id == NULL){
        return ERR_UNDEFINED;
    }
    if(id->ctype == FUNCTION){
        return ERR_TYPE;
    }

    AstType type = id->dtype;
    expr->type = type;

    return ERR_OK;
}


/*kontrola IF podmienky, scope | struct conditional | scopes | statement*/
ErrorCode IF_analysis(AstStatement* statement, ScopeStack *stack){
    if (statement == NULL || statement->kind != AST_STMT_IF || stack == NULL){
        return ERR_INTERNAL;
    }

    //podmienka
    AstExpr* con = statement->as.conditional.condition;
    if(con == NULL){
        return ERR_INTERNAL;
    }

    //then_branch
    //else_branch

    return ERR_OK;
}

/*cyklus while - telo scope*/
ErrorCode WHILE_analysis(void){
    return ERR_INTERNAL;
}

/*kontrola funkcie definicia, telo, parametre*/
ErrorCode FUN_analysis(void){
    return ERR_INTERNAL;
}

/*kontrola existencie funkcie, ci sedia argumenty-pocet,navratovy typ voci parametrom*/
ErrorCode FUNCALL_analysis(AstExpr *expr, ScopeStack *stack){
    /*zatial len pre testovanie*/
    (void)expr;
    (void)stack;

    return ERR_INTERNAL;
}

/*kontrola navratovej hodnoty voci navratovemu typu funkcie*/
ErrorCode RETURN_analysis(void){
    return ERR_INTERNAL;
}

/*sprava scopes v blokoch*/
ErrorCode BLOCK_analysis(void){
    return ERR_INTERNAL;
}

/*HLAVNA FUNKCIA - vybera potrebnu analyzu, kontrola tiel funkcii, pamatove uvolnovanie*/
/*
ErrorCode SEMANTIC_analysis(AstProgram *program){
    return ERR_OK;
}*/

/*-------------------------------------------------------------------------------------------------*/
/*je ciselny datovy typ?*/
bool is_numeric(AstType type) {
    return (type == AST_TYPE_INT || type == AST_TYPE_DOUBLE);
}

/*pomocna funkcia pre EXPR_analysis*/
ErrorCode UNARY_analysis(AstExpr *expr, ScopeStack *stack) {
    if (expr == NULL || stack == NULL || expr->kind != AST_EXPR_UNARY) {
        return ERR_INTERNAL;
    }

    AstExpr *operand = expr->as.unary.operand;

    if (operand == NULL) {
        return ERR_INTERNAL;
    }

    ErrorCode error = EXPR_analysis(operand, stack);
    if (error != ERR_OK) {
        return error;
    }

    switch (expr->as.unary.op) {
    case AST_OP_NEGATE:
        if (!is_numeric(operand->type)) {
            return ERR_TYPE;
        }

        expr->type = operand->type;
        return ERR_OK;

    case AST_OP_NOT:
        if (operand->type != AST_TYPE_BOOLEAN) {
            return ERR_TYPE;
        }

        expr->type = AST_TYPE_BOOLEAN;
        return ERR_OK;

    default:
        return ERR_INTERNAL;
    }
}

/*pomocna funkcia pre EXPR_analysis*/
ErrorCode BINARY_analysis(AstExpr *expr, ScopeStack *stack) {
    if (expr == NULL || stack == NULL || expr->kind != AST_EXPR_BINARY) {
        return ERR_INTERNAL;
    }

    AstExpr *left = expr->as.binary.left;
    AstExpr *right = expr->as.binary.right;

    if (left == NULL || right == NULL) {
        return ERR_INTERNAL;
    }

    ErrorCode error = EXPR_analysis(left, stack);
    if (error != ERR_OK) {
        return error;
    }

    error = EXPR_analysis(right, stack);
    if (error != ERR_OK) {
        return error;
    }

    AstType left_type = left->type;
    AstType right_type = right->type;

    switch (expr->as.binary.op) {
    case AST_OP_ADD:
    case AST_OP_SUBTRACT:
    case AST_OP_MULTIPLY:
    case AST_OP_DIVIDE:
        if (!is_numeric(left_type) || !is_numeric(right_type)){
            return ERR_TYPE;
        }

        if (left_type != right_type) {
            return ERR_TYPE;
        }

        expr->type = left_type;
        return ERR_OK;

    case AST_OP_LESS:
    case AST_OP_LESS_EQUAL:
    case AST_OP_GREATER:
    case AST_OP_GREATER_EQUAL:
        if (!is_numeric(left_type) || left_type != right_type) {
            return ERR_TYPE;
        }

        expr->type = AST_TYPE_BOOLEAN;
        return ERR_OK;

    case AST_OP_EQUAL:
    case AST_OP_NOT_EQUAL:
        if (left_type != right_type) {
            return ERR_TYPE;
        }

        expr->type = AST_TYPE_BOOLEAN;
        return ERR_OK;

    case AST_OP_AND:
    case AST_OP_OR:
        if (left_type != AST_TYPE_BOOLEAN ||
            right_type != AST_TYPE_BOOLEAN) {
            return ERR_TYPE;
        }

        expr->type = AST_TYPE_BOOLEAN;
        return ERR_OK;

    default:
        return ERR_INTERNAL;
    }
}