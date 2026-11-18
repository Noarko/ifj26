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

#include "ast.h"
#include <stdio.h>

// Vypíše sa reťazec ako konštanta jazyka IFJcode26 (včetne prefixu "string@")
void cg_string(FILE *out, const char *str);
// Vypíše sa celé číslo ako konštanta jazyka IFJcode26 (včetne "int@" + číslo v
// desiatkovej sústave)
void cg_int(FILE *out, long long value);
// Vypíše sa desatinné číslo ako konštanta jazyka IFJcode26 (včetne "float@" +
// formát %a)
void cg_float(FILE *out, double value);
typedef struct {
  const char *name;
  int scope;
  AstType type;
} CgName;

typedef struct {
  FILE *out;
  const char *gen_function;
  int counter_label;
  CgName *names;
  int name_capacity;
  int name_count;
  int counter_scope;
  int current_scope;
  bool returns_unit;
  bool returns_double;
  const AstProgram *program;
} CodeGen;
// Kontext generátora sa inicializuje a výstup pôjde na out
void cg_init(CodeGen *code_gen, FILE *out);
// Nastaví sa meno generovanej funkcie a vynuluje sa počítadlo labelov
void cg_set_function(CodeGen *code_gen, const char *name);
// Vráti nové ID pre label
int cg_new_label_id(CodeGen *code_gen);
// Vypíše sa label s daným ID v tvare $funkcia$druh$cislo$cast
void cg_label_name(CodeGen *code_gen, const char *kind, int id,
                   const char *part);
// Vypíše sa začiatok programu
void cg_program_start(CodeGen *code_gen, const char *main_name);
// Vypíše sa koniec programu
void cg_program_end(CodeGen *code_gen);
// Vypíše premennú rámca s čišlom rozsahu platnosti
void cg_variable(CodeGen *code_gen, const char *name, int scope);
// Vypíše definíciu premennej a nový riadok
void cg_define_variable(CodeGen *code_gen, const char *name, int scope);
// Vypíše začiatok funkcie (label, createframe, pushframe)
void cg_function_start(CodeGen *code_gen, const char *name);
// Vypíše koniec funkcie (popframe, return)
void cg_function_end(CodeGen *code_gen);
// Vypíše pushe premennej, vloží hodnotu do zásobníka
void cg_push_variable(CodeGen *code_gen, const char *name, int scope);
// Vypíše popy premennej, vyberie hodnotu zo zásobníka
void cg_pop_variable(CodeGen *code_gen, const char *name, int scope);
// Vypíše volanie funkcie s daným menom
void cg_call(CodeGen *code_gen, const char *name);
// Vypíše clear, vyčistí zásobník
void cg_clear(CodeGen *code_gen);
// Vložia konštantu na zásobník
void cg_push_int(CodeGen *code_gen, long long value);

void cg_push_float(CodeGen *code_gen, double value);

void cg_push_string(CodeGen *code_gen, const char *str);

void cg_push_nil(CodeGen *code_gen);

void cg_int_to_float(CodeGen *code_gen);
// Sčítanie
void cg_add(CodeGen *code_gen);
// Odčítanie
void cg_sub(CodeGen *code_gen);
// Násobenie
void cg_mul(CodeGen *code_gen);
// Delenie integerov
void cg_div_int(CodeGen *code_gen);
// Delenie floatov
void cg_div_float(CodeGen *code_gen);
// Spojenie dvoch reťazcov v zásobníku
void cg_concat(CodeGen *code_gen);
// Porovnanie a vloženie výsledku do zásobníka ako boolean
void cg_less(CodeGen *code_gen);
void cg_more(CodeGen *code_gen);
void cg_equal(CodeGen *code_gen);
void cg_less_equal(CodeGen *code_gen);
void cg_more_equal(CodeGen *code_gen);
void cg_not_equal(CodeGen *code_gen);
// Negácia intu
void cg_negate_int(CodeGen *code_gen);
// Negácia floatu
void cg_negate_float(CodeGen *code_gen);
// If, zavolá sa keď je podmienka na zásobníku
int cg_if_start(CodeGen *code_gen);
// If, skok na koniec ifu a na začiatok elseu
void cg_if_else(CodeGen *code_gen, int id);
// If, koniec ifu
void cg_if_end(CodeGen *code_gen, int id);
// While, označenie začiatku cyklu, vracia ID pre condition a end
int cg_while_start(CodeGen *code_gen);
// While, zavolá sa keď je podmienka na zásobníku, ak nie skončí cyklus
void cg_while_condition(CodeGen *code_gen, int id);
// While, koniec cyklu, skočí späť na začiatok cyklu
void cg_while_end(CodeGen *code_gen, int id);
// Vyberie a vypíše hodnotu zo zásobníka, vypisuje inštrukciov WRITE
void cg_print(CodeGen *code_gen);
// Vyberie a vypíše hodnotu zo zásobníka a vypíše "()"
void cg_print_unit(CodeGen *code_gen);
// Prečíta riadok a vloží ho na zásobník
void cg_read_line(CodeGen *code_gen);
// Prečíta int a vloží ho na zásobník
void cg_read_int(CodeGen *code_gen);
// Prečíta double a vloží ho na zásobník
void cg_read_double(CodeGen *code_gen);
// Prevedie int na string
void cg_to_str_int(CodeGen *code_gen);
// Prevedie double na string
void cg_to_str_float(CodeGen *code_gen);
// Nahradí hodnotu reťazcom
void cg_to_str_unit(CodeGen *code_gen);
// Odsekne desatinnú časť
void cg_to_int(CodeGen *code_gen);
// Zistí dĺžku reťazca
void cg_str_length(CodeGen *code_gen);
// Prevedie na jednoznakový reťazec s daným ASCII kódom
void cg_char(CodeGen *code_gen);
// ASCII kód znaku na indexe i, alebo -1, vkladá výsledok na argumenty s a i na
// zásobník
void cg_ord(CodeGen *code_gen);
// Vystrihne časť reťazca, ak indexy nedávajú zmysel dá chybu 40
void cg_substr(CodeGen *code_gen);
// Vygeneruje výraz a výsledok dá na vrchol zásobníka
void cg_expr(CodeGen *code_gen, const AstExpr *expr);
// Vygeneruje telo funkcie, najprv vypíše DEFVAR potom príkazy
void cg_function_body(CodeGen *code_gen, const AstBlock *body);
// Vygeneruje celý program vrátane volania funkcie označenej @main.
void cg_program(CodeGen *code_gen, const AstProgram *program);
#endif // CODEGEN_H
