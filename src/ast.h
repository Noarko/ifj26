/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: ast.h
 * Popis: Abstraktní syntaktický strom (vnitřní reprezentace).
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef AST_H
#define AST_H

#include <stdbool.h>
#include <stddef.h>

#include "error.h"

typedef struct AstExpr AstExpr;
typedef struct AstExprArgument AstExprArgument;

typedef enum {
  AST_TYPE_UNSPECIFIED = 0,
  AST_TYPE_INT,
  AST_TYPE_DOUBLE,
  AST_TYPE_STRING,
  AST_TYPE_UNIT,
  AST_TYPE_BOOLEAN,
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
  AST_OP_NOT,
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
} AstOperator;

struct AstExprArgument {
  AstExpr *expression;
  AstExprArgument *next;
};

/** A tree owns its strings, children and arguments. Children must not be
 * shared. */
struct AstExpr {
  AstExprKind kind;
  AstType type; /**< Filled by semantic analysis; initially unspecified. */
  union {
    long long integer;
    double decimal;
    bool boolean;
    char *text; /**< Decoded string value or identifier. */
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

/** Constructors return NULL on allocation failure; text is copied. */
AstExpr *ast_expr_integer(long long value);
AstExpr *ast_expr_double(double value);
AstExpr *ast_expr_boolean(bool value);
AstExpr *ast_expr_unit(void);
AstExpr *ast_expr_string(const char *value);
AstExpr *ast_expr_identifier(const char *name);
AstExpr *ast_expr_call(const char *name);

/** Parents take ownership of children only on success. */
AstExpr *ast_expr_unary(AstOperator op, AstExpr *operand);
AstExpr *ast_expr_binary(AstOperator op, AstExpr *left, AstExpr *right);

/** Appends in source order; the caller keeps argument on failure. */
ErrorCode ast_expr_call_add_argument(AstExpr *call, AstExpr *argument);

/** Recursively releases an expression; NULL is allowed. */
void ast_expr_free(AstExpr *expression);

typedef struct AstParameter {
  char *name;
  AstType type;
  struct AstParameter *next;
} AstParameter;

/** Owns the function name and the linked list of parameters in source order. */
typedef struct {
  char *name;
  AstParameter *parameters;
  AstType return_type;
  bool is_main;
} AstFunctionHeader;

/** Releases the owned data and resets the header to an empty state. */
void ast_function_header_free(AstFunctionHeader *header);

#endif // AST_H
