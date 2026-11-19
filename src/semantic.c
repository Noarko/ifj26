/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: semantic.c
 * Popis: Sémantické kontroly a odvozování typů.
 * Autoři: Lucia Lempochnerova (xlempol00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "semantic.h"
#include "symtable.h"
#include "error.h"


/*potrebne pomocne funkcie*/

/*kontrola pravidiel @main*/
ErrorCode MAIN_analysis(){

}

/*Kontrola deklaracie premennych*/
ErrorCode DECLAR_analysis(){

}

/*Kontrola identifikatorov, existencia*/
ErrorCode IDENTIF_analysis(){

}

/*Kontrola priradenia hodnoty do premennej, menitelnost a typ*/
ErrorCode ASSIGN_analysis(){

}

/*Kontrola typoov vyrazov*/
ErrorCode EXPR_analysis(){

}

/*kontrola IF podmienky, scope*/
ErrorCode IF_analysis(){

}

/*cyklus while - telo scope*/
ErrorCode WHILE_analysis(){

}

/*kontrola funkcie definicia, telo, parametre*/
ErrorCode FUN_analysis(){

}

/*kontrola existencie funkcie, ci sedia argumenty-pocet,navratovy typ voci parametrom*/
ErrorCode FUNCALL_analysis(){

}

/*kontrola navratovej hodnoty voci navratovemu typu funkcie*/
ErrorCode RETURN_analysis(){

}

/*sprava scopes v blokoch*/
ErrorCode BLOCK_analysis(){

}

/*HLAVNA FUNKCIA - vybera potrebnu analyzu, kontrola tiel funkcii, pamatove uvolnovanie*/
/*ErrorCode SEMANTIC_analysis(AstProgram *program){

}
*/
