/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: codegen.c
 * Popis: Generátor cílového kódu IFJcode26.
 * Autoři: Andrej Cakó (xcakoan00)
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "codegen.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>
// Implementácia codegen.h
void cg_string(FILE *out, const char *str) {
  fputs("string@", out);

  for (const char *const_c = str; *const_c != '\0'; const_c++) {
    unsigned char c = (unsigned char)*const_c;

    if (c <= 32 || c == '#' || c == '\\') {
      fprintf(out, "\\%03d", c);
    } else
      fputc(c, out);
  }
}
// Implementácia codegen.h
void cg_int(FILE *out, long long value) { fprintf(out, "int@%lld", value); }
// Implementácia codegen.h
void cg_float(FILE *out, double value) { fprintf(out, "float@%a", value); }
// Implementácia codegen.h
void cg_init(CodeGen *code_gen, FILE *out) {
  code_gen->out = out;
  code_gen->gen_function = "";
  code_gen->counter_label = 0;
  code_gen->name_count = 0;
  code_gen->names = NULL;
  code_gen->name_capacity = 0;
  code_gen->counter_scope = 0;
  code_gen->current_scope = 0;
  code_gen->returns_unit = false;
  code_gen->returns_double = false;
  code_gen->program = NULL;
}
// Implementácia codegen.h
void cg_set_function(CodeGen *code_gen, const char *name) {
  code_gen->gen_function = name;
  code_gen->counter_label = 0;
}
// Implementácia codegen.h
int cg_new_label_id(CodeGen *code_gen) {
  code_gen->counter_label++;
  return code_gen->counter_label;
}
// Implementácia codegen.h
void cg_label_name(CodeGen *code_gen, const char *kind, int id,
                   const char *part) {
  fprintf(code_gen->out, "$%s$%s$%d$%s", code_gen->gen_function, kind, id,
          part);
}
// Implementácia codegen.h
void cg_program_start(CodeGen *code_gen, const char *main_name) {
  fprintf(code_gen->out, ".IFJcode26\n");
  fprintf(code_gen->out, "CALL $%s\n", main_name);
  fprintf(code_gen->out, "EXIT int@0\n");
}
// Implementácia codegen.h
void cg_program_end(CodeGen *code_gen) { (void)code_gen; }
// Implementácia codegen.h
void cg_variable(CodeGen *code_gen, const char *name, int scope) {
  fprintf(code_gen->out, "LF@%s$%d", name, scope);
}
// Implementácia codegen.h
void cg_define_variable(CodeGen *code_gen, const char *name, int scope) {
  fprintf(code_gen->out, "DEFVAR ");
  cg_variable(code_gen, name, scope);
  fprintf(code_gen->out, "\n");
}
// Implementácia codegen.h
void cg_function_start(CodeGen *code_gen, const char *name) {
  cg_set_function(code_gen, name);
  fprintf(code_gen->out, "LABEL $%s\n", name);
  fprintf(code_gen->out, "CREATEFRAME\n");
  fprintf(code_gen->out, "PUSHFRAME\n");
  fprintf(code_gen->out, "DEFVAR LF@%%left\n");
  fprintf(code_gen->out, "DEFVAR LF@%%right\n");
  fprintf(code_gen->out, "DEFVAR LF@%%str\n");
  fprintf(code_gen->out, "DEFVAR LF@%%start\n");
  fprintf(code_gen->out, "DEFVAR LF@%%end\n");
  fprintf(code_gen->out, "DEFVAR LF@%%len\n");
  fprintf(code_gen->out, "DEFVAR LF@%%cond\n");
}
// Implementácia codegen.h
void cg_function_end(CodeGen *code_gen) {
  fprintf(code_gen->out, "POPFRAME\n");
  fprintf(code_gen->out, "RETURN\n");
}
// Implementácia codegen.h
void cg_push_variable(CodeGen *code_gen, const char *name, int scope) {
  fprintf(code_gen->out, "PUSHS ");
  cg_variable(code_gen, name, scope);
  fprintf(code_gen->out, "\n");
}
// Implementácia codegen.h
void cg_pop_variable(CodeGen *code_gen, const char *name, int scope) {
  fprintf(code_gen->out, "POPS ");
  cg_variable(code_gen, name, scope);
  fprintf(code_gen->out, "\n");
}
// Implementácia codegen.h
void cg_call(CodeGen *code_gen, const char *name) {
  fprintf(code_gen->out, "CALL $%s\n", name);
}
// Implementácia codegen.h
// AI (Claude), prompt: "funexp pada lebo CLEARS zmaze zasobnik volajuceho".
// Zahodí jednu hodnotu z vrcholu zásobníka, zvyšok patrí volajúcemu.
void cg_clear(CodeGen *code_gen) { fprintf(code_gen->out, "POPS LF@%%left\n"); }
// Implementácia codegen.h
void cg_push_int(CodeGen *code_gen, long long value) {
  fprintf(code_gen->out, "PUSHS ");
  cg_int(code_gen->out, value);
  fprintf(code_gen->out, "\n");
}
// Implementácia codegen.h
void cg_push_float(CodeGen *code_gen, double value) {
  fprintf(code_gen->out, "PUSHS ");
  cg_float(code_gen->out, value);
  fprintf(code_gen->out, "\n");
}
// Implementácia codegen.h
void cg_push_string(CodeGen *code_gen, const char *str) {
  fprintf(code_gen->out, "PUSHS ");
  cg_string(code_gen->out, str);
  fprintf(code_gen->out, "\n");
}
// Implementácia codegen.h
void cg_push_nil(CodeGen *code_gen) {
  fprintf(code_gen->out, "PUSHS nil@nil\n");
}
// Implementácia codegen.h
void cg_int_to_float(CodeGen *code_gen) {
  fprintf(code_gen->out, "INT2FLOATS\n");
}
// Implementácia codegen.h
void cg_add(CodeGen *code_gen) { fprintf(code_gen->out, "ADDS\n"); }
// Implementácia codegen.h
void cg_sub(CodeGen *code_gen) { fprintf(code_gen->out, "SUBS\n"); }
// Implementácia codegen.h
void cg_mul(CodeGen *code_gen) { fprintf(code_gen->out, "MULS\n"); }
// Implementácia codegen.h
void cg_div_int(CodeGen *code_gen) { fprintf(code_gen->out, "IDIVS\n"); }
// Implementácia codegen.h
void cg_div_float(CodeGen *code_gen) { fprintf(code_gen->out, "DIVS\n"); }
// Implementácia codegen.h - pravý operand je navrchu
void cg_concat(CodeGen *code_gen) {
  fprintf(code_gen->out, "POPS LF@%%right\n");
  fprintf(code_gen->out, "POPS LF@%%left\n");
  fprintf(code_gen->out, "CONCAT LF@%%left LF@%%left LF@%%right\n");
  fprintf(code_gen->out, "PUSHS LF@%%left\n");
}
// Implementácia codegen.h
void cg_less(CodeGen *code_gen) { fprintf(code_gen->out, "LTS\n"); }
// Implementácia codegen.h
void cg_more(CodeGen *code_gen) { fprintf(code_gen->out, "GTS\n"); }
// Implementácia codegen.h
void cg_equal(CodeGen *code_gen) { fprintf(code_gen->out, "EQS\n"); }
// Implementácia codegen.h - A <= B <=> NOT(A > B)
void cg_less_equal(CodeGen *code_gen) {
  fprintf(code_gen->out, "GTS\n");
  fprintf(code_gen->out, "NOTS\n");
}
// Implementácia codegen.h - A >= B <=> NOT(A < B)
void cg_more_equal(CodeGen *code_gen) {
  fprintf(code_gen->out, "LTS\n");
  fprintf(code_gen->out, "NOTS\n");
}
// Implementácia codegen.h - A != B <=> NOT(A == B)
void cg_not_equal(CodeGen *code_gen) {
  fprintf(code_gen->out, "EQS\n");
  fprintf(code_gen->out, "NOTS\n");
}
// Implementácia codegen.h
void cg_negate_int(CodeGen *code_gen) {
  cg_push_int(code_gen, -1);
  fprintf(code_gen->out, "MULS\n");
}
// Implementácia codegen.h
void cg_negate_float(CodeGen *code_gen) {
  cg_push_float(code_gen, -1.0);
  fprintf(code_gen->out, "MULS\n");
}
// Implementácia codegen.h
int cg_if_start(CodeGen *code_gen) {
  int id = cg_new_label_id(code_gen);
  fprintf(code_gen->out, "PUSHS bool@false\n");
  fprintf(code_gen->out, "JUMPIFEQS ");
  cg_label_name(code_gen, "if", id, "else");
  fprintf(code_gen->out, "\n");
  return id;
}
// Implementácia codegen.h
void cg_if_else(CodeGen *code_gen, int id) {
  fprintf(code_gen->out, "JUMP ");
  cg_label_name(code_gen, "if", id, "end");
  fprintf(code_gen->out, "\nLABEL ");
  cg_label_name(code_gen, "if", id, "else");
  fprintf(code_gen->out, "\n");
}
// Implementácia codegen.h
void cg_if_end(CodeGen *code_gen, int id) {
  fprintf(code_gen->out, "LABEL ");
  cg_label_name(code_gen, "if", id, "end");
  fprintf(code_gen->out, "\n");
}
// Implementácia codegen.h
int cg_while_start(CodeGen *code_gen) {
  int id = cg_new_label_id(code_gen);
  fprintf(code_gen->out, "LABEL ");
  cg_label_name(code_gen, "while", id, "start");
  fprintf(code_gen->out, "\n");
  return id;
}
// Implementácia codegen.h
void cg_while_condition(CodeGen *code_gen, int id) {
  fprintf(code_gen->out, "PUSHS bool@false\n");
  fprintf(code_gen->out, "JUMPIFEQS ");
  cg_label_name(code_gen, "while", id, "end");
  fprintf(code_gen->out, "\n");
}
// Implementácia codegen.h
void cg_while_end(CodeGen *code_gen, int id) {
  fprintf(code_gen->out, "JUMP ");
  cg_label_name(code_gen, "while", id, "start");
  fprintf(code_gen->out, "\nLABEL ");
  cg_label_name(code_gen, "while", id, "end");
  fprintf(code_gen->out, "\n");
}
// Implementácia codegen.h
void cg_print(CodeGen *code_gen) {
  fprintf(code_gen->out, "POPS LF@%%left\n");
  fprintf(code_gen->out, "WRITE LF@%%left\n");
  fprintf(code_gen->out, "PUSHS nil@nil\n");
}
// Implementácia codegen.h
void cg_print_unit(CodeGen *code_gen) {
  fprintf(code_gen->out, "POPS LF@%%left\n");
  fprintf(code_gen->out, "WRITE string@()\n");
  fprintf(code_gen->out, "PUSHS nil@nil\n");
}
// Implementácia codegen.h
void cg_read_line(CodeGen *code_gen) {
  fprintf(code_gen->out, "READ LF@%%left string\n");
  fprintf(code_gen->out, "PUSHS LF@%%left\n");
}
// Implementácia codegen.h
void cg_read_int(CodeGen *code_gen) {
  int id = cg_new_label_id(code_gen);
  fprintf(code_gen->out, "READ LF@%%left int\n");

  fprintf(code_gen->out, "JUMPIFEQ ");
  cg_label_name(code_gen, "read", id, "zero");
  fprintf(code_gen->out, " LF@%%left nil@nil\n");

  fprintf(code_gen->out, "LT LF@%%cond LF@%%left int@-2147483648\n");
  fprintf(code_gen->out, "JUMPIFEQ ");
  cg_label_name(code_gen, "read", id, "zero");
  fprintf(code_gen->out, " LF@%%cond bool@true\n");

  fprintf(code_gen->out, "GT LF@%%cond LF@%%left int@2147483647\n");
  fprintf(code_gen->out, "JUMPIFEQ ");
  cg_label_name(code_gen, "read", id, "zero");
  fprintf(code_gen->out, " LF@%%cond bool@true\n");

  fprintf(code_gen->out, "JUMP ");
  cg_label_name(code_gen, "read", id, "ok");
  fprintf(code_gen->out, "\nLABEL ");
  cg_label_name(code_gen, "read", id, "zero");
  fprintf(code_gen->out, "\nMOVE LF@%%left int@0\n");
  fprintf(code_gen->out, "LABEL ");
  cg_label_name(code_gen, "read", id, "ok");
  fprintf(code_gen->out, "\nPUSHS LF@%%left\n");
}
// Implementácia codegen.h
void cg_read_double(CodeGen *code_gen) {
  int id = cg_new_label_id(code_gen);
  fprintf(code_gen->out, "READ LF@%%left float\n");
  fprintf(code_gen->out, "JUMPIFNEQ ");
  cg_label_name(code_gen, "read", id, "ok");
  fprintf(code_gen->out, " LF@%%left nil@nil\n");
  fprintf(code_gen->out, "MOVE LF@%%left float@0x0p+0\n");
  fprintf(code_gen->out, "LABEL ");
  cg_label_name(code_gen, "read", id, "ok");
  fprintf(code_gen->out, "\nPUSHS LF@%%left\n");
}
// Implementácia codegen.h
void cg_to_str_int(CodeGen *code_gen) { fprintf(code_gen->out, "INT2STRS\n"); }
// Implementácia codegen.h
void cg_to_str_float(CodeGen *code_gen) {
  fprintf(code_gen->out, "FLOAT2STRS\n");
}
// Implementácia codegen.h
void cg_to_str_unit(CodeGen *code_gen) {
  fprintf(code_gen->out, "POPS LF@%%left\n");
  fprintf(code_gen->out, "PUSHS string@()\n");
}
// Implementácia codegen.h
void cg_to_int(CodeGen *code_gen) { fprintf(code_gen->out, "FLOAT2INTS\n"); }
// Implementácia codegen.h
void cg_str_length(CodeGen *code_gen) {
  fprintf(code_gen->out, "POPS LF@%%left\n");
  fprintf(code_gen->out, "STRLEN LF@%%left LF@%%left\n");
  fprintf(code_gen->out, "PUSHS LF@%%left\n");
}
// Implementácia codegen.h
void cg_char(CodeGen *code_gen) { fprintf(code_gen->out, "INT2CHARS\n"); }
// Implementácia codegen.h
void cg_ord(CodeGen *code_gen) {
  int id = cg_new_label_id(code_gen);
  fprintf(code_gen->out, "POPS LF@%%start\n");
  fprintf(code_gen->out, "POPS LF@%%str\n");
  fprintf(code_gen->out, "STRLEN LF@%%len LF@%%str\n");
  // i < 0 (mimo reťazca)
  fprintf(code_gen->out, "LT LF@%%cond LF@%%start int@0\n");
  fprintf(code_gen->out, "JUMPIFEQ ");
  cg_label_name(code_gen, "ord", id, "out");
  fprintf(code_gen->out, " LF@%%cond bool@true\n");
  // i >= dĺžka (mimo reťazca)
  fprintf(code_gen->out, "LT LF@%%cond LF@%%start LF@%%len\n");
  fprintf(code_gen->out, "JUMPIFEQ ");
  cg_label_name(code_gen, "ord", id, "out");
  fprintf(code_gen->out, " LF@%%cond bool@false\n");
  // index je v poriadku -> ASCII kód
  fprintf(code_gen->out, "STRI2INT LF@%%cond LF@%%str LF@%%start\n");
  fprintf(code_gen->out, "PUSHS LF@%%cond\n");
  fprintf(code_gen->out, "JUMP ");
  cg_label_name(code_gen, "ord", id, "end");
  fprintf(code_gen->out, "\nLABEL ");
  cg_label_name(code_gen, "ord", id, "out");
  fprintf(code_gen->out, "\nPUSHS int@-1\n");
  fprintf(code_gen->out, "LABEL ");
  cg_label_name(code_gen, "ord", id, "end");
  fprintf(code_gen->out, "\n");
}
// Implementácia codegen.h
void cg_substr(CodeGen *code_gen) {
  int id = cg_new_label_id(code_gen);
  // argumenty zo zásobníka odzadu
  fprintf(code_gen->out, "POPS LF@%%end\n");
  fprintf(code_gen->out, "POPS LF@%%start\n");
  fprintf(code_gen->out, "POPS LF@%%str\n");
  fprintf(code_gen->out, "STRLEN LF@%%len LF@%%str\n");
  // kontroly pre chybu 40
  fprintf(code_gen->out, "LT LF@%%cond LF@%%start int@0\n");
  fprintf(code_gen->out, "JUMPIFEQ ");
  cg_label_name(code_gen, "substr", id, "error");
  fprintf(code_gen->out, " LF@%%cond bool@true\n");

  fprintf(code_gen->out, "LT LF@%%cond LF@%%end int@0\n");
  fprintf(code_gen->out, "JUMPIFEQ ");
  cg_label_name(code_gen, "substr", id, "error");
  fprintf(code_gen->out, " LF@%%cond bool@true\n");

  fprintf(code_gen->out, "GT LF@%%cond LF@%%start LF@%%end\n");
  fprintf(code_gen->out, "JUMPIFEQ ");
  cg_label_name(code_gen, "substr", id, "error");
  fprintf(code_gen->out, " LF@%%cond bool@true\n");

  fprintf(code_gen->out, "LT LF@%%cond LF@%%start LF@%%len\n");
  fprintf(code_gen->out, "JUMPIFEQ ");
  cg_label_name(code_gen, "substr", id, "error");
  fprintf(code_gen->out, " LF@%%cond bool@false\n");

  fprintf(code_gen->out, "GT LF@%%cond LF@%%end LF@%%len\n");
  fprintf(code_gen->out, "JUMPIFEQ ");
  cg_label_name(code_gen, "substr", id, "error");
  fprintf(code_gen->out, " LF@%%cond bool@true\n");
  // výsledok = "", kým start != end k výsledku sa pridá znak str[start],
  // start++
  fprintf(code_gen->out, "MOVE LF@%%left string@\n");
  fprintf(code_gen->out, "LABEL ");
  cg_label_name(code_gen, "substr", id, "loop");
  fprintf(code_gen->out, "\nJUMPIFEQ ");
  cg_label_name(code_gen, "substr", id, "done");
  fprintf(code_gen->out, " LF@%%start LF@%%end\n");
  fprintf(code_gen->out, "GETCHAR LF@%%right LF@%%str LF@%%start\n");
  fprintf(code_gen->out, "CONCAT LF@%%left LF@%%left LF@%%right\n");
  fprintf(code_gen->out, "ADD LF@%%start LF@%%start int@1\n");
  fprintf(code_gen->out, "JUMP ");
  cg_label_name(code_gen, "substr", id, "loop");
  // chyba 40 - sem sa skáče z kontroly
  fprintf(code_gen->out, "\nLABEL ");
  cg_label_name(code_gen, "substr", id, "error");
  fprintf(code_gen->out, "\nEXIT int@40\n");
  // koniec dá výsledok na zásobník
  fprintf(code_gen->out, "LABEL ");
  cg_label_name(code_gen, "substr", id, "done");
  fprintf(code_gen->out, "\nPUSHS LF@%%left\n");
}
// Pridá premennú do tabuľky v aktuálnom rozsahu
static void cg_declare(CodeGen *code_gen, const char *name, AstType type) {
  if (code_gen->name_count == code_gen->name_capacity) {
    int new_capacity =
        code_gen->name_capacity == 0 ? 16 : code_gen->name_capacity * 2;
    CgName *new_names = realloc(code_gen->names, new_capacity * sizeof(CgName));
    if (new_names == NULL) {
      // Nedostatok pamäte je interná chyba prekladača, podľa zadania končí
      // kódom 99.
      fprintf(stderr, "Interna chyba: nedostatok pamate.\n");
      exit(ERR_INTERNAL);
    }
    code_gen->names = new_names;
    code_gen->name_capacity = new_capacity;
  }
  code_gen->names[code_gen->name_count].name = name;
  code_gen->names[code_gen->name_count].scope = code_gen->current_scope;
  code_gen->names[code_gen->name_count].type = type;
  code_gen->name_count++;
}
// Nájde najvnútornejšiu premennú s daným menom a vráti číslo jej rozsahu
static int cg_lookup(CodeGen *code_gen, const char *name) {
  for (int i = code_gen->name_count - 1; i >= 0; i--) {
    if (strcmp(code_gen->names[i].name, name) == 0)
      return code_gen->names[i].scope;
  }
  return 0;
}
// Nájde najvnútornejšiu premennú s daným menom a vráti jej typ.
static AstType cg_lookup_type(CodeGen *code_gen, const char *name) {
  for (int i = code_gen->name_count - 1; i >= 0; i--) {
    if (strcmp(code_gen->names[i].name, name) == 0)
      return code_gen->names[i].type;
  }
  return AST_TYPE_UNSPECIFIED;
}
// Vráti typ výrazu, pri literáloch ho určí aj bez sémantickej analýzy
static AstType cg_type(const AstExpr *expr) {
  switch (expr->kind) {
  case AST_EXPR_INTEGER:
    return AST_TYPE_INT;
  case AST_EXPR_DOUBLE:
    return AST_TYPE_DOUBLE;
  case AST_EXPR_STRING:
    return AST_TYPE_STRING;
  case AST_EXPR_UNIT:
    return AST_TYPE_UNIT;
  default:
    return expr->type;
  }
}
// Nájde hlavičku používateľskej funkcie podľa mena, pri vstavaných funkciách
// vráti NULL.
static const AstFunctionHeader *cg_find_function(CodeGen *code_gen,
                                                 const char *name) {
  if (code_gen->program == NULL)
    return NULL;
  for (const AstFunction *f = code_gen->program->functions; f != NULL;
       f = f->next) {
    if (strcmp(f->header.name, name) == 0)
      return &f->header;
  }
  return NULL;
}
// Vloží argumenty na zásobník zľava doprava a zavolá vstavanú alebo vlastnú
// funkciu
static void cg_call_expr(CodeGen *code_gen, const AstExpr *expr) {
  const char *name = expr->as.call.name;
  AstType first = AST_TYPE_UNSPECIFIED;
  if (expr->as.call.arguments != NULL)
    first = cg_type(expr->as.call.arguments->expression);

  const AstFunctionHeader *callee = cg_find_function(code_gen, name);
  const AstParameter *param = callee != NULL ? callee->parameters : NULL;
  for (const AstExprArgument *a = expr->as.call.arguments; a != NULL;
       a = a->next) {
    cg_expr(code_gen, a->expression);
    // Ak má parameter volanej funkcie typ Double a argument je Int, hodnota sa
    // prevedie na Double.
    if (param != NULL) {
      if (param->type == AST_TYPE_DOUBLE &&
          cg_type(a->expression) == AST_TYPE_INT)
        cg_int_to_float(code_gen);
      param = param->next;
    } else if (callee == NULL && strcmp(name, "toInt") == 0 &&
               cg_type(a->expression) == AST_TYPE_INT)
      cg_int_to_float(code_gen);
  }

  if (strcmp(name, "print") == 0) {
    if (first == AST_TYPE_UNIT)
      cg_print_unit(code_gen);
    else
      cg_print(code_gen);
  } else if (strcmp(name, "readLine") == 0) {
    cg_read_line(code_gen);
  } else if (strcmp(name, "readInt") == 0) {
    cg_read_int(code_gen);
  } else if (strcmp(name, "readDouble") == 0) {
    cg_read_double(code_gen);
  } else if (strcmp(name, "toStr") == 0) {
    if (first == AST_TYPE_DOUBLE)
      cg_to_str_float(code_gen);
    else if (first == AST_TYPE_UNIT)
      cg_to_str_unit(code_gen);
    else if (first != AST_TYPE_STRING)
      cg_to_str_int(code_gen);
  } else if (strcmp(name, "toInt") == 0) {
    cg_to_int(code_gen);
  } else if (strcmp(name, "strLength") == 0) {
    cg_str_length(code_gen);
  } else if (strcmp(name, "subStr") == 0) {
    cg_substr(code_gen);
  } else if (strcmp(name, "ord") == 0) {
    cg_ord(code_gen);
  } else if (strcmp(name, "chr") == 0) {
    cg_char(code_gen);
  } else {
    cg_call(code_gen, name);
  }
}
// Vloží oba operandy na zásobník, prevádza Int na Double a vykoná operáciu
static void cg_binary(CodeGen *code_gen, const AstExpr *expr) {
  const AstExpr *left = expr->as.binary.left;
  const AstExpr *right = expr->as.binary.right;
  AstType left_type = cg_type(left);
  AstType right_type = cg_type(right);
  bool to_float = left_type == AST_TYPE_DOUBLE || right_type == AST_TYPE_DOUBLE;

  cg_expr(code_gen, left);
  if (to_float && left_type == AST_TYPE_INT)
    cg_int_to_float(code_gen);
  cg_expr(code_gen, right);
  if (to_float && right_type == AST_TYPE_INT)
    cg_int_to_float(code_gen);

  switch (expr->as.binary.op) {
  case AST_OP_ADD:
    if (left->type == AST_TYPE_STRING)
      cg_concat(code_gen);
    else
      cg_add(code_gen);
    break;
  case AST_OP_SUBTRACT:
    cg_sub(code_gen);
    break;
  case AST_OP_MULTIPLY:
    cg_mul(code_gen);
    break;
  case AST_OP_DIVIDE:
    if (to_float)
      cg_div_float(code_gen);
    else
      cg_div_int(code_gen);
    break;
  case AST_OP_LESS:
    cg_less(code_gen);
    break;
  case AST_OP_LESS_EQUAL:
    cg_less_equal(code_gen);
    break;
  case AST_OP_GREATER:
    cg_more(code_gen);
    break;
  case AST_OP_GREATER_EQUAL:
    cg_more_equal(code_gen);
    break;
  case AST_OP_EQUAL:
    cg_equal(code_gen);
    break;
  case AST_OP_NOT_EQUAL:
    cg_not_equal(code_gen);
    break;
  default:
    break;
  }
}
// Implementácia codegen.h
void cg_expr(CodeGen *code_gen, const AstExpr *expr) {
  switch (expr->kind) {
  case AST_EXPR_INTEGER:
    cg_push_int(code_gen, expr->as.integer);
    break;
  case AST_EXPR_DOUBLE:
    cg_push_float(code_gen, expr->as.decimal);
    break;
  case AST_EXPR_STRING:
    cg_push_string(code_gen, expr->as.text);
    break;
  case AST_EXPR_UNIT:
    cg_push_nil(code_gen);
    break;
  case AST_EXPR_UNARY:
    cg_expr(code_gen, expr->as.unary.operand);
    if (expr->type == AST_TYPE_DOUBLE)
      cg_negate_float(code_gen);
    else
      cg_negate_int(code_gen);
    break;
  case AST_EXPR_BINARY:
    cg_binary(code_gen, expr);
    break;
  case AST_EXPR_CALL:
    cg_call_expr(code_gen, expr);
    break;
  case AST_EXPR_IDENTIFIER:
    cg_push_variable(code_gen, expr->as.text,
                     cg_lookup(code_gen, expr->as.text));
    break;
  default:
    break;
  }
}
// Prvý prechod vypíše DEFVAR pre každú deklaráciu bloku aj vo vnorených blokoch
static void cg_define_block(CodeGen *code_gen, const AstBlock *block) {
  int scope = ++code_gen->counter_scope;
  for (const AstStatement *s = block->statements; s != NULL; s = s->next) {
    switch (s->kind) {
    case AST_STMT_DECLARATION:
      cg_define_variable(code_gen, s->as.declaration.name, scope);
      break;
    case AST_STMT_IF:
      cg_define_block(code_gen, &s->as.conditional.then_branch);
      cg_define_block(code_gen, &s->as.conditional.else_branch);
      break;
    case AST_STMT_WHILE:
      cg_define_block(code_gen, &s->as.loop.body);
      break;
    default:
      break;
    }
  }
}

static void cg_block(CodeGen *code_gen, const AstBlock *block);
// Vygeneruje kód pre jeden príkaz
static void cg_statement(CodeGen *code_gen, const AstStatement *s) {
  switch (s->kind) {
  case AST_STMT_DECLARATION:
    cg_expr(code_gen, s->as.declaration.initializer);
    if (s->as.declaration.declared_type == AST_TYPE_DOUBLE &&
        cg_type(s->as.declaration.initializer) == AST_TYPE_INT)
      cg_int_to_float(code_gen);
    AstType var_type = s->as.declaration.declared_type;
    if (var_type == AST_TYPE_UNSPECIFIED)
      var_type = cg_type(s->as.declaration.initializer);
    cg_declare(code_gen, s->as.declaration.name, var_type);
    cg_pop_variable(code_gen, s->as.declaration.name, code_gen->current_scope);
    break;
  case AST_STMT_ASSIGNMENT:
    cg_expr(code_gen, s->as.assignment.value);
    if (cg_lookup_type(code_gen, s->as.assignment.name) == AST_TYPE_DOUBLE &&
        cg_type(s->as.assignment.value) == AST_TYPE_INT)
      cg_int_to_float(code_gen);
    cg_pop_variable(code_gen, s->as.assignment.name,
                    cg_lookup(code_gen, s->as.assignment.name));
    break;
  case AST_STMT_EXPRESSION:
    cg_expr(code_gen, s->as.expression);
    if (s->next != NULL || code_gen->current_scope != 1)
      cg_clear(code_gen);
    else if (code_gen->returns_double &&
             cg_type(s->as.expression) == AST_TYPE_INT)
      cg_int_to_float(code_gen);
    break;
  case AST_STMT_RETURN:
    if (s->as.return_value != NULL) {
      cg_expr(code_gen, s->as.return_value);
      if (code_gen->returns_double &&
          cg_type(s->as.return_value) == AST_TYPE_INT)
        cg_int_to_float(code_gen);
    }
    if (s->as.return_value == NULL || code_gen->returns_unit) {
      // AI (Claude): "funexp pada lebo CLEARS zmaze zasobnik volajuceho".
      // Hodnotu zahodí len vtedy, keď nejaká je.
      if (s->as.return_value != NULL)
        cg_clear(code_gen);
      cg_push_nil(code_gen);
    }
    cg_function_end(code_gen);
    break;
  case AST_STMT_IF: {
    cg_expr(code_gen, s->as.conditional.condition);
    int id = cg_if_start(code_gen);
    cg_block(code_gen, &s->as.conditional.then_branch);
    cg_if_else(code_gen, id);
    cg_block(code_gen, &s->as.conditional.else_branch);
    cg_if_end(code_gen, id);
    break;
  }
  case AST_STMT_WHILE: {
    int id = cg_while_start(code_gen);
    cg_expr(code_gen, s->as.loop.condition);
    cg_while_condition(code_gen, id);
    cg_block(code_gen, &s->as.loop.body);
    cg_while_end(code_gen, id);
    break;
  }
  default:
    break;
  }
}
// Druhý prechod pridelí bloku nové číslo a na konci odstráni jeho premenné z
// tabuľky
static void cg_block(CodeGen *code_gen, const AstBlock *block) {
  int saved_scope = code_gen->current_scope;
  int saved_count = code_gen->name_count;
  code_gen->current_scope = ++code_gen->counter_scope;
  for (const AstStatement *s = block->statements; s != NULL; s = s->next)
    cg_statement(code_gen, s);
  code_gen->name_count = saved_count;
  code_gen->current_scope = saved_scope;
}

// Implementácia codegen.h
void cg_function_body(CodeGen *code_gen, const AstBlock *body) {
  code_gen->counter_scope = 0;
  cg_define_block(code_gen, body);
  code_gen->counter_scope = 0;
  cg_block(code_gen, body);
}
// Vyberie parametre zo zásobníka od posledného po prvý
static void cg_pop_parameters(CodeGen *code_gen, const AstParameter *p) {
  if (p == NULL)
    return;
  cg_pop_parameters(code_gen, p->next);
  cg_pop_variable(code_gen, p->name, 1);
}

// Vygeneruje jednu funkciu vrátane parametrov a návratovej hodnoty
static void cg_function(CodeGen *code_gen, const AstFunction *function) {
  const AstFunctionHeader *header = &function->header;
  const AstStatement *last = function->body.last_statement;
  code_gen->returns_unit = header->return_type == AST_TYPE_UNIT;
  code_gen->returns_double = header->return_type == AST_TYPE_DOUBLE;

  cg_function_start(code_gen, header->name);

  // Parametre patria do rozsahu 1, rovnako ako telo funkcie
  code_gen->name_count = 0;
  code_gen->current_scope = 1;
  for (const AstParameter *p = header->parameters; p != NULL; p = p->next) {
    cg_define_variable(code_gen, p->name, 1);
    cg_declare(code_gen, p->name, p->type);
  }
  cg_pop_parameters(code_gen, header->parameters);

  cg_function_body(code_gen, &function->body);

  // Funkcia typu Unit vracia (), inak výsledok posledného výrazu alebo ()
  if (code_gen->returns_unit) {
    // AI (Claude): "funexp pada lebo CLEARS zmaze zasobnik volajuceho".
    // Výsledok posledného výrazu sa zahodí.
    if (last != NULL && last->kind == AST_STMT_EXPRESSION)
      cg_clear(code_gen);
    cg_push_nil(code_gen);
  } else if (last == NULL || last->kind != AST_STMT_EXPRESSION) {
    cg_push_nil(code_gen);
  }
  cg_function_end(code_gen);
}

// Implementácia codegen.h
void cg_program(CodeGen *code_gen, const AstProgram *program) {
  const char *main_name = "";
  code_gen->program = program;
  for (const AstFunction *f = program->functions; f != NULL; f = f->next) {
    if (f->header.is_main)
      main_name = f->header.name;
  }
  cg_program_start(code_gen, main_name);
  for (const AstFunction *f = program->functions; f != NULL; f = f->next)
    cg_function(code_gen, f);
  cg_program_end(code_gen);
  free(code_gen->names);
  code_gen->names = NULL;
  code_gen->name_count = 0;
  code_gen->name_capacity = 0;
}