/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: ast.h
 * Popis: Abstraktní syntaktický strom (vnitřní reprezentace).
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 * AI (Codex), prompt: "Přidej do AST NOT, AND a OR, ať expr projde překladem."
 */

#ifndef AST_H
#define AST_H

#include <stdbool.h>
#include <stddef.h>

#include "error.h"

typedef struct AstExpr AstExpr;
typedef struct AstExprArgument AstExprArgument;

/** Pozice začátku konstrukce; nuly znamenají, že zdroj pozici neposkytl. */
typedef struct {
  size_t line;
  size_t column;
} AstLocation;

typedef enum {
  AST_TYPE_UNSPECIFIED = 0,
  AST_TYPE_INT,
  AST_TYPE_DOUBLE,
  AST_TYPE_STRING,
  AST_TYPE_UNIT,
  AST_TYPE_BOOLEAN, /**< Interní výsledek porovnání v podmínce, ne anotace. */
} AstType;

typedef enum {
  AST_EXPR_INTEGER,
  AST_EXPR_DOUBLE,
  AST_EXPR_STRING,
  AST_EXPR_BOOLEAN,
  AST_EXPR_UNIT,
  AST_EXPR_IDENTIFIER,
  AST_EXPR_UNARY,
  AST_EXPR_BINARY,
  AST_EXPR_CALL,
} AstExprKind;

typedef enum {
  AST_OP_NEGATE,
  AST_OP_ADD,
  AST_OP_SUBTRACT,
  AST_OP_MULTIPLY,
  AST_OP_DIVIDE,
  AST_OP_LESS,
  AST_OP_LESS_EQUAL,
  AST_OP_GREATER,
  AST_OP_GREATER_EQUAL,
  AST_OP_EQUAL,
  AST_OP_NOT_EQUAL,
  AST_OP_AND,
  AST_OP_OR,
  AST_OP_NOT,
} AstOperator;

struct AstExprArgument {
  AstExpr *expression;
  AstExprArgument *next;
};

/** kind určuje, kterou větev unionu as smíme použít. Například:
 *   kind == AST_EXPR_INTEGER  -> as.integer
 *   kind == AST_EXPR_BINARY   -> as.binary.left a as.binary.right
 * Strom vlastní své řetězce, potomky i argumenty. Potomci se nesmějí sdílet. */
struct AstExpr {
  AstExprKind kind;
  AstLocation location;
  AstType type; /**< Doplní sémantika, zpočátku AST_TYPE_UNSPECIFIED. */
  union {
    long long integer;
    double decimal;
    bool boolean;
    char *text; /**< Dekódovaný obsah řetězce nebo jméno identifikátoru. */
    struct {
      AstOperator op;
      AstExpr *operand;
    } unary;
    struct {
      AstOperator op;
      AstExpr *left;
      AstExpr *right;
    } binary;
    struct {
      char *name;
      AstExprArgument *arguments;
      AstExprArgument *last_argument;
      size_t argument_count;
    } call;
  } as;
};

/** Konstruktory vytvoří jeden uzel a při chybě vrací NULL. Text kopírují,
 * takže následné čtení scanneru nezmění jména ani řetězce uložené v AST. */
AstExpr *ast_expr_integer(long long value);
AstExpr *ast_expr_double(double value);
/** Zachované rozhraní pro expr.c; základní parser Boolean literály nepřijímá.
 */
AstExpr *ast_expr_boolean(bool value);
AstExpr *ast_expr_unit(void);
AstExpr *ast_expr_string(const char *value);
AstExpr *ast_expr_identifier(const char *name);
AstExpr *ast_expr_call(const char *name);

/** Rodič přebírá vlastnictví potomků jen při úspěchu.
 * Unární operátory jsou AST_OP_NEGATE a AST_OP_NOT, ostatní jsou binární. */
AstExpr *ast_expr_unary(AstOperator op, AstExpr *operand);
AstExpr *ast_expr_binary(AstOperator op, AstExpr *left, AstExpr *right);

/** Připojí argument na konec; při chybě zůstává vlastníkem volající. */
ErrorCode ast_expr_call_add_argument(AstExpr *call, AstExpr *argument);

/** Rekurzivně uvolní výraz včetně potomků; NULL je povolen. */
void ast_expr_free(AstExpr *expression);

typedef struct AstParameter {
  char *name;
  AstType type;
  struct AstParameter *next;
} AstParameter;

/** Vlastní jméno funkce a seznam parametrů v pořadí zdrojového kódu. */
typedef struct {
  char *name;
  AstParameter *parameters;
  AstType return_type;
  bool is_main;
} AstFunctionHeader;

/** Uvolní vlastněná data a vynuluje hlavičku. Přijímá i NULL. */
void ast_function_header_free(AstFunctionHeader *header);

typedef struct AstStatement AstStatement;
typedef struct AstFunction AstFunction;

/** Pořadí příkazů je významové: poslední příkaz může určit výsledek funkce.
 * Každý blok současně vymezuje rozsah platnosti pro sémantickou analýzu. */
typedef struct {
  AstStatement *statements;
  AstStatement *last_statement;
  size_t statement_count;
  size_t indentation;
} AstBlock;

typedef enum {
  AST_STMT_DECLARATION,
  AST_STMT_ASSIGNMENT,
  AST_STMT_EXPRESSION,
  AST_STMT_RETURN,
  AST_STMT_IF,
  AST_STMT_WHILE,
} AstStatementKind;

/** kind opět vybírá data v as, například AST_STMT_DECLARATION používá
 * as.declaration. next znamená další příkaz ve stejném bloku, ne vnoření.
 * Vnořené bloky mají vlastní seznamy v as.conditional nebo as.loop.
 * Příkaz vlastní všechny své potomky, seznam příkazů vlastní blok. */
struct AstStatement {
  AstStatementKind kind;
  AstLocation location;
  AstStatement *next;
  union {
    struct {
      char *name;
      bool is_mutable;       /**< var = true, val = false. */
      AstType declared_type; /**< UNSPECIFIED znamená odvození typu. */
      AstExpr *initializer;  /**< Povinný výraz nebo samostatné volání. */
    } declaration;
    struct {
      char *name;
      AstExpr *value;
    } assignment;
    AstExpr *expression;   /**< Výraz i samostatné volání funkce. */
    AstExpr *return_value; /**< NULL odlišuje holý return od return (). */
    struct {
      AstExpr *condition;
      AstBlock then_branch;
      AstBlock else_branch;
    } conditional;
    struct {
      AstExpr *condition;
      AstBlock body;
    } loop;
  } as;
};

struct AstFunction {
  AstFunctionHeader header;
  AstLocation location;
  AstBlock body;
  bool single_line_body;
  AstFunction *next;
};

/** Celý program vlastní seznam funkcí v pořadí zdrojového souboru. Prolog
 * nemá sémantický význam, proto se po kontrole do stromu neukládá. */
typedef struct {
  AstFunction *functions;
  AstFunction *last_function;
  size_t function_count;
} AstProgram;

/** Prázdné uzly: při chybě alokace NULL. Pole následně vyplňuje parser.
 * Nulování zaručuje, že lze bezpečně uvolnit i částečně vyplněný uzel. */
AstStatement *ast_statement_new(AstStatementKind kind);
AstFunction *ast_function_new(void);

/** Připojení přebírá vlastnictví pouze při úspěchu. Vstupní uzel musí být
 * samostatný a nesmí už patřit jinému bloku/programu. */
ErrorCode ast_block_add_statement(AstBlock *block, AstStatement *statement);
ErrorCode ast_program_add_function(AstProgram *program, AstFunction *function);

/** Uvolnění příkazu/funkce nezahrnuje souseda next; seznam prochází vlastník.
 * Všechny destruktory přijímají NULL, blok a program navíc vynulují obsah. */
void ast_statement_free(AstStatement *statement);
void ast_block_free(AstBlock *block);
void ast_function_free(AstFunction *function);
void ast_program_free(AstProgram *program);

#endif // AST_H
