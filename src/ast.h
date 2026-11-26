/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: ast.h
 * Popis: Abstraktní syntaktický strom (vnitřní reprezentace).
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 * AI (Codex), prompt: "Přidej do AST NOT, AND a OR, ať expr projde překladem."
 * AI (Codex) - po celou dobu implementace jsem ho aktivně používal jako rádce,
 * vysvětlovače a pro review kódu
 */

#ifndef AST_H
#define AST_H

#include <stdbool.h>
#include <stddef.h>

#include "error.h"

typedef struct AstExpr AstExpr;
typedef struct AstExprArgument AstExprArgument;
typedef struct AstConditional AstConditional;
typedef struct AstLambda AstLambda;
typedef struct AstMatchCase AstMatchCase;
typedef struct AstInterpolationPart AstInterpolationPart;

/** Pozice začátku konstrukce. Nuly znamenají, že zdroj pozici neposkytl. */
typedef struct {
  size_t line;
  size_t column;
} AstLocation;

/** Jednoduchý typ používaný i sémantikou a generátorem. Složené anotace
 * se ukládají samostatně do AstTypeSyntax. */
typedef enum {
  AST_TYPE_UNSPECIFIED = 0,
  AST_TYPE_INT,
  AST_TYPE_DOUBLE,
  AST_TYPE_STRING,
  AST_TYPE_UNIT,
  AST_TYPE_BOOLEAN,
} AstType;

/** Tvary typových anotací, které může parser přečíst ze zdrojového kódu. */
typedef enum {
  AST_TYPE_SYNTAX_PRIMITIVE,
  AST_TYPE_SYNTAX_NAMED,
  AST_TYPE_SYNTAX_LIST,
  AST_TYPE_SYNTAX_FUNCTION,
  AST_TYPE_SYNTAX_UNION,
} AstTypeSyntaxKind;

/** Uzel vlastní údaje vybrané druhem kind a případný následující typ.
 * Pole next propojuje vstupní typy ve funkční signatuře. */
typedef struct AstTypeSyntax {
  AstTypeSyntaxKind kind;
  AstLocation location;
  struct AstTypeSyntax *next;
  union {
    AstType primitive;
    char *name;
    struct AstTypeSyntax *element;
    struct {
      struct AstTypeSyntax *parameters;
      struct AstTypeSyntax *result;
    } function;
    struct {
      struct AstTypeSyntax *left;
      struct AstTypeSyntax *right;
    } members;
  } as;
} AstTypeSyntax;

/** Hranice skupin v plochém seznamu parametrů nebo argumentů.
 * Prázdné () má vlastní uzel s count == 0. Chybějící skupina má NULL. */
typedef struct AstListGroup {
  size_t count;
  struct AstListGroup *next;
} AstListGroup;

typedef enum {
  AST_EXPR_INTEGER,
  AST_EXPR_DOUBLE,
  AST_EXPR_STRING,
  AST_EXPR_BOOLEAN,
  AST_EXPR_UNIT,
  AST_EXPR_IDENTIFIER,
  AST_EXPR_UNARY,
  AST_EXPR_BINARY,
  AST_EXPR_CALL,  /**< Volání funkce uvedené jménem. */
  AST_EXPR_APPLY, /**< Volání členu nebo jiného výrazu. */
  AST_EXPR_MEMBER,
  AST_EXPR_IF,
  AST_EXPR_RANGE,
  AST_EXPR_INTERPOLATED,
  AST_EXPR_LAMBDA,
  AST_EXPR_MATCH,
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
  AST_OP_CONCAT,
} AstOperator;

/** Položka vlastněného seznamu argumentů nebo stráží cyklu. */
struct AstExprArgument {
  AstExpr *expression;
  AstExprArgument *next;
};

/** Druh kind určuje aktivní variantu as. Celočíselný literál používá
 * as.integer, binární operace as.binary. Každý řetězec a podstrom má
 * jediného vlastníka, který jej při uvolnění uzlu uklidí. */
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
      char *name; /**< Jméno volané funkce u AST_EXPR_CALL. */
      AstExprArgument *arguments;
      AstExprArgument *last_argument;
      size_t argument_count;
      AstListGroup *groups; /**< Počty argumentů v jednotlivých závorkách. */
      AstExpr *callee;      /**< Volaný výraz u AST_EXPR_APPLY. */
    } call;
    struct {
      AstExpr *receiver;
      char *name;
    } member;
    AstConditional *conditional;
    struct {
      AstExpr *start;
      AstExpr *end;
      AstExpr *step;  /**< Výraz za by, pokud byl uveden. */
      bool inclusive; /**< to zahrnuje konec, until ho vynechává. */
    } range;
    AstInterpolationPart *interpolation;
    AstLambda *lambda;
    struct {
      AstExpr *subject;
      AstMatchCase *cases;
    } match;
  } as;
};

/** Část interpolace. Příznak is_text odlišuje doslovný text od hodnoty
 * k převodu na řetězec, i když sama vložená hodnota má typ String. */
struct AstInterpolationPart {
  AstExpr *value; /**< Textový úsek jako String nebo vložený výraz. */
  bool is_text;
  AstInterpolationPart *next;
};

/** Konstruktory vytvoří jeden uzel a při chybě vrací NULL. Text kopírují,
 * takže následné čtení scanneru nezmění jména ani řetězce uložené v AST. */
AstExpr *ast_expr_integer(long long value);
AstExpr *ast_expr_double(double value);
AstExpr *ast_expr_boolean(bool value);
AstExpr *ast_expr_unit(void);
AstExpr *ast_expr_string(const char *value);
AstExpr *ast_expr_identifier(const char *name);
AstExpr *ast_expr_call(const char *name);
/** Vytvoří nulovaný uzel pro postupné doplnění parserem. */
AstExpr *ast_expr_new(AstExprKind kind);

/** Rodič přebírá vlastnictví potomků jen při úspěchu.
 * Unární operátory jsou AST_OP_NEGATE a AST_OP_NOT, ostatní jsou binární. */
AstExpr *ast_expr_unary(AstOperator op, AstExpr *operand);
AstExpr *ast_expr_binary(AstOperator op, AstExpr *left, AstExpr *right);

/** Připojí argument na konec plochého seznamu. Hranice skupin vyplňuje
 * parser zvlášť. Při chybě zůstává vlastníkem argumentu volající. */
ErrorCode ast_expr_call_add_argument(AstExpr *call, AstExpr *argument);

/** Rekurzivně uvolní výraz včetně potomků. Přijímá i NULL. */
void ast_expr_free(AstExpr *expression);

typedef struct AstParameter {
  char *name;
  AstType type;
  struct AstParameter *next;
  AstTypeSyntax *type_syntax; /**< Anotace ve tvaru přečteném parserem. */
} AstParameter;

/** Hlavička vlastní jméno funkce, parametry v pořadí zápisu a anotaci
 * výsledku. Seznam parameter_groups zachovává rozdělení parametrů do závorek.
 */
typedef struct {
  char *name;
  AstParameter *parameters;
  AstType return_type;
  bool is_main;
  AstListGroup *parameter_groups;
  AstTypeSyntax *return_type_syntax;
} AstFunctionHeader;

/** Uvolní vlastněná data a vynuluje hlavičku. Přijímá i NULL. */
void ast_function_header_free(AstFunctionHeader *header);

typedef struct AstStatement AstStatement;
typedef struct AstFunction AstFunction;

/** Poslední příkaz bloku může určit výslednou hodnotu. Blok také vymezuje
 * rozsah platnosti místních deklarací pro sémantickou analýzu. */
typedef struct {
  AstStatement *statements;
  AstStatement *last_statement;
  size_t statement_count;
  size_t indentation;
} AstBlock;

/** Sdílená reprezentace příkazu if a podmíněného výrazu.
 * Větev else if tvoří další příkaz if v else_branch. */
struct AstConditional {
  AstExpr *condition;
  AstBlock then_branch;
  AstBlock else_branch;
  bool has_else; /**< V programu byla uvedena větev else. */
};

/** Anonymní funkce. Výrazové tělo se ukládá jako blok s jedním příkazem. */
struct AstLambda {
  AstParameter *parameters;
  AstBlock body;
};

typedef enum {
  AST_PATTERN_LITERAL,
  AST_PATTERN_TYPED,
  AST_PATTERN_CONSTRUCTOR,
  AST_PATTERN_WILDCARD,
} AstPatternKind;

/** Větev match s volitelnou stráží. Druh vzoru určuje, zda větev nese
 * literál, typovanou vazbu nebo jméno konstruktoru se seznamem vazeb. */
struct AstMatchCase {
  AstLocation location;
  AstPatternKind kind;
  AstExpr *literal;
  char *name; /**< Jméno vazby nebo konstruktoru. */
  AstTypeSyntax *type;
  AstParameter *bindings; /**< Jména vazeb ve vzoru konstruktoru. */
  AstExpr *guard;
  AstExpr *result;
  AstMatchCase *next;
};

typedef enum {
  AST_STMT_DECLARATION,
  AST_STMT_ASSIGNMENT,
  AST_STMT_EXPRESSION,
  AST_STMT_RETURN,
  AST_STMT_IF,
  AST_STMT_WHILE,
  AST_STMT_FOR,
} AstStatementKind;

/** Druh kind určuje aktivní variantu as. Přes next jsou propojeni sousedé
 * ve stejném bloku. Větve podmínek i těla cyklů mají vlastní seznamy. */
struct AstStatement {
  AstStatementKind kind;
  AstLocation location;
  AstStatement *next;
  union {
    struct {
      char *name;
      bool is_mutable;       /**< var = true, val = false. */
      AstType declared_type; /**< Vyplní se u jednoduché anotace. */
      AstExpr *initializer;
      AstTypeSyntax *type_syntax; /**< NULL, pokud se má typ odvodit. */
    } declaration;
    struct {
      char *name;
      AstExpr *value;
    } assignment;
    AstExpr *expression;   /**< Výraz i samostatné volání funkce. */
    AstExpr *return_value; /**< NULL odlišuje holý return od return (). */
    AstConditional conditional;
    struct {
      AstExpr *condition;
      AstBlock body;
    } loop;
    struct {
      char *variable;
      AstExpr *source; /**< Například celočíselný rozsah nebo seznam. */
      AstExprArgument *guards; /**< Podmínky v pořadí zápisu. */
      AstBlock body;
    } for_loop;
  } as;
};

struct AstFunction {
  AstFunctionHeader header;
  AstLocation location;
  AstBlock body;
  bool single_line_body; /**< Výrazové tělo začalo na řádku hlavičky. */
  AstFunction *next;
};

typedef enum {
  AST_TOP_TYPE_ALIAS,
  AST_TOP_CASE_CLASS,
  AST_TOP_EXTENSION,
} AstTopLevelKind;

/** Deklarace na nejvyšší úrovni kromě běžných funkcí.
 * Alias vlastní anotaci, datová třída atributy a extension příjemce a metody.
 */
typedef struct AstTopLevel {
  AstTopLevelKind kind;
  AstLocation location;
  char *name; /**< Jméno aliasu nebo třídy. */
  union {
    AstTypeSyntax *alias;
    AstParameter *attributes;
    struct {
      AstParameter *receiver;
      AstFunction *methods;
    } extension;
  } as;
  struct AstTopLevel *next;
} AstTopLevel;

/** Program vlastní zvlášť běžné funkce a ostatní globální deklarace.
 * Každý seznam zachovává pořadí svých položek ve zdrojovém kódu.
 * Povinný import se pouze zkontroluje a do AST se neukládá. */
typedef struct {
  AstFunction *functions;
  AstFunction *last_function;
  size_t function_count;
  AstTopLevel *declarations;
  AstTopLevel *last_declaration;
} AstProgram;

/** Vytvoří prázdný uzel pro parser. Při chybě alokace vrátí NULL.
 * Nulování zaručuje, že lze bezpečně uvolnit i částečně vyplněný uzel. */
AstStatement *ast_statement_new(AstStatementKind kind);
AstFunction *ast_function_new(void);

/** Připojení přebírá vlastnictví pouze při úspěchu. Vstupní uzel musí být
 * samostatný a nesmí už patřit jinému bloku/programu. */
ErrorCode ast_block_add_statement(AstBlock *block, AstStatement *statement);
ErrorCode ast_program_add_function(AstProgram *program, AstFunction *function);

/** Sousední příkaz nebo funkci uvolňuje vlastník seznamu.
 * Všechny destruktory přijímají NULL, blok a program navíc vynulují obsah. */
void ast_statement_free(AstStatement *statement);
void ast_block_free(AstBlock *block);
void ast_function_free(AstFunction *function);
void ast_program_free(AstProgram *program);

#endif // AST_H
