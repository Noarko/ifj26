/* Jednotkove testy rozpracovaneho semantic.c (IFJ26).
 * Spustaj z korena repozitara; testy nevyzaduju scanner ani parser.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "error.h"
#include "symtable.h"

/* Zatial nie su v semantic.h: deklaracie iba pre testovanie.
 * Ak neskor zmenis signatury, uprav aj tieto prototypy. */
ErrorCode MAIN_analysis(AstProgram *program);
ErrorCode EXPR_analysis(AstExpr *expr, ScopeStack *stack);
ErrorCode IDENTIF_analysis(AstExpr *expr, ScopeStack *stack);
ErrorCode DECLAR_analysis(AstStatement *statement, ScopeStack *stack);
ErrorCode ASSIGN_analysis(AstStatement *statement, ScopeStack *stack);

static int passed = 0;
static int failed = 0;

static void check(const char *name, ErrorCode actual, ErrorCode expected) {
    if (actual == expected) {
        printf("[OK]   %s\n", name);
        passed++;
    } else {
        printf("[FAIL] %s: expected %d, got %d\n", name,
               (int)expected, (int)actual);
        failed++;
    }
}

static void check_type(const char *name, AstType actual, AstType expected) {
    if (actual == expected) {
        printf("[OK]   %s\n", name);
        passed++;
    } else {
        printf("[FAIL] %s: expected type %d, got %d\n", name,
               (int)expected, (int)actual);
        failed++;
    }
}

static char *copy_name(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p != NULL) memcpy(p, s, n);
    return p;
}

static AstStatement *make_declaration(const char *name, bool mutable,
                                      AstType type, AstExpr *init) {
    AstStatement *s = ast_statement_new(AST_STMT_DECLARATION);
    if (s == NULL) return NULL;
    s->as.declaration.name = copy_name(name);
    s->as.declaration.is_mutable = mutable;
    s->as.declaration.declared_type = type;
    s->as.declaration.initializer = init;
    if (s->as.declaration.name == NULL) {
        ast_statement_free(s);
        return NULL;
    }
    return s;
}

static AstStatement *make_assignment(const char *name, AstExpr *value) {
    AstStatement *s = ast_statement_new(AST_STMT_ASSIGNMENT);
    if (s == NULL) return NULL;
    s->as.assignment.name = copy_name(name);
    s->as.assignment.value = value;
    if (s->as.assignment.name == NULL) {
        ast_statement_free(s);
        return NULL;
    }
    return s;
}

static void test_expressions(ScopeStack *stack) {
    AstExpr *e = ast_expr_integer(42);
    check("integer literal", EXPR_analysis(e, stack), ERR_OK);
    check_type("integer type", e->type, AST_TYPE_INT);
    ast_expr_free(e);

    e = ast_expr_double(2.5);
    check("double literal", EXPR_analysis(e, stack), ERR_OK);
    check_type("double type", e->type, AST_TYPE_DOUBLE);
    ast_expr_free(e);

    e = ast_expr_string("ahoj");
    check("string literal", EXPR_analysis(e, stack), ERR_OK);
    check_type("string type", e->type, AST_TYPE_STRING);
    ast_expr_free(e);

    e = ast_expr_unit();
    check("unit literal", EXPR_analysis(e, stack), ERR_OK);
    check_type("unit type", e->type, AST_TYPE_UNIT);
    ast_expr_free(e);

    e = ast_expr_binary(AST_OP_ADD, ast_expr_integer(5), ast_expr_integer(3));
    check("5 + 3", EXPR_analysis(e, stack), ERR_OK);
    check_type("sum type", e->type, AST_TYPE_INT);
    ast_expr_free(e);

    e = ast_expr_binary(AST_OP_GREATER, ast_expr_integer(5), ast_expr_integer(3));
    check("5 > 3", EXPR_analysis(e, stack), ERR_OK);
    check_type("comparison type", e->type, AST_TYPE_BOOLEAN);
    ast_expr_free(e);

    e = ast_expr_unary(AST_OP_NEGATE, ast_expr_integer(5));
    check("unary -5", EXPR_analysis(e, stack), ERR_OK);
    check_type("unary type", e->type, AST_TYPE_INT);
    ast_expr_free(e);

    e = ast_expr_binary(AST_OP_ADD, ast_expr_integer(5), ast_expr_string("x"));
    check("invalid 5 + string", EXPR_analysis(e, stack), ERR_TYPE);
    ast_expr_free(e);

    check("NULL expression", EXPR_analysis(NULL, stack), ERR_INTERNAL);
}

static void test_variables(ScopeStack *stack) {
    AstStatement *s = make_declaration("x", true, AST_TYPE_INT,
                                        ast_expr_integer(10));
    check("declare var x: Int", DECLAR_analysis(s, stack), ERR_OK);
    ast_statement_free(s);

    AstExpr *e = ast_expr_identifier("x");
    check("find x", IDENTIF_analysis(e, stack), ERR_OK);
    check_type("x has type Int", e->type, AST_TYPE_INT);
    ast_expr_free(e);

    e = ast_expr_identifier("unknown");
    check("undefined variable", IDENTIF_analysis(e, stack), ERR_UNDEFINED);
    ast_expr_free(e);

    s = make_assignment("x", ast_expr_integer(20));
    check("assign x = 20", ASSIGN_analysis(s, stack), ERR_OK);
    ast_statement_free(s);

    s = make_assignment("x", ast_expr_string("wrong"));
    check("assign wrong type to x", ASSIGN_analysis(s, stack), ERR_TYPE);
    ast_statement_free(s);

    s = make_declaration("x", true, AST_TYPE_INT, ast_expr_integer(2));
    check("duplicate x", DECLAR_analysis(s, stack), ERR_REDEFINITION);
    ast_statement_free(s);

    s = make_declaration("y", false, AST_TYPE_UNSPECIFIED,
                         ast_expr_integer(8));
    check("infer type of val y", DECLAR_analysis(s, stack), ERR_OK);
    ast_statement_free(s);

    s = make_assignment("y", ast_expr_integer(9));
    check("cannot assign to val y", ASSIGN_analysis(s, stack), ERR_IMMUTABLE);
    ast_statement_free(s);

    check("push nested scope", Scope_Push(stack), ERR_OK);
    e = ast_expr_identifier("x");
    check("outer x visible in nested scope", IDENTIF_analysis(e, stack), ERR_OK);
    ast_expr_free(e);
    Scope_Pop(stack);
}

static void test_main_annotation(void) {
    AstProgram program = {0};
    check("missing @main", MAIN_analysis(&program), ERR_UNDEFINED);

    AstFunction *a = ast_function_new();
    AstFunction *b = ast_function_new();
    if (a == NULL || b == NULL) {
        fprintf(stderr, "Out of memory in test_main_annotation\n");
        exit(2);
    }
    a->header.is_main = true;
    a->header.return_type = AST_TYPE_UNIT;
    a->header.name = copy_name("start"); /* lubovolny platny nazov */
    b->header.is_main = true;
    b->header.return_type = AST_TYPE_UNIT;
    b->header.name = copy_name("other");

    check("add first function", ast_program_add_function(&program, a), ERR_OK);
    check("single @main", MAIN_analysis(&program), ERR_OK);
    check("add second function", ast_program_add_function(&program, b), ERR_OK);
    check("duplicate @main", MAIN_analysis(&program), ERR_REDEFINITION);
    ast_program_free(&program);
}

int main(void) {
    ScopeStack stack;
    Scope_Init(&stack);
    if (Scope_Push(&stack) != ERR_OK) {
        fprintf(stderr, "Cannot initialize scope\n");
        return 2;
    }

    test_expressions(&stack);
    test_variables(&stack);
    test_main_annotation();

    Scope_Free(&stack);
    printf("\nRESULT: %d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
