/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser_dump.c
 * Popis: Ladiaci výpis AST pre ručnú kontrolu parsera (nie je súčasť prekladača).
 *
 * Vygenerované AI (Claude), prompt: "daj mi testy na ktorych si to testoval".
 * Preklad: gcc -std=c11 -Isrc tests/unit/parser_dump.c src/ast.c src/token.c
 *          src/parser.c src/parser_body.c src/parser_types.c src/scanner.c
 *          src/expr.c -o /tmp/dump
 * Použitie: /tmp/dump tests/syntax/ok_factorial.ifj
 */
#include <stdio.h>
#include "parser.h"
#include "scanner.h"
static void dump_expr(AstExpr*e){ if(!e){printf("NULL");return;}
 switch(e->kind){case AST_EXPR_INTEGER:printf("%lld",e->as.integer);break;case AST_EXPR_DOUBLE:printf("%g",e->as.decimal);break;
 case AST_EXPR_STRING:printf("\"%s\"",e->as.text);break;case AST_EXPR_IDENTIFIER:printf("%s",e->as.text);break;case AST_EXPR_UNIT:printf("()");break;
 case AST_EXPR_UNARY:printf("(neg ");dump_expr(e->as.unary.operand);printf(")");break;
 case AST_EXPR_BINARY:printf("(op%d ",e->as.binary.op);dump_expr(e->as.binary.left);printf(" ");dump_expr(e->as.binary.right);printf(")");break;
 case AST_EXPR_CALL:printf("%s(",e->as.call.name);for(AstExprArgument*a=e->as.call.arguments;a;a=a->next){dump_expr(a->expression);printf(",");}printf(")");break;default:printf("?");}}
static void dump_block(AstBlock*b,int ind){for(AstStatement*s=b->statements;s;s=s->next){printf("%*s",ind,"");
 switch(s->kind){case AST_STMT_DECLARATION:printf("%s %s = ",s->as.declaration.is_mutable?"var":"val",s->as.declaration.name);dump_expr(s->as.declaration.initializer);puts("");break;
 case AST_STMT_ASSIGNMENT:printf("%s = ",s->as.assignment.name);dump_expr(s->as.assignment.value);puts("");break;
 case AST_STMT_EXPRESSION:printf("expr ");dump_expr(s->as.expression);puts("");break;
 case AST_STMT_RETURN:printf("return ");dump_expr(s->as.return_value);puts("");break;
 case AST_STMT_IF:printf("if ");dump_expr(s->as.conditional.condition);puts("");dump_block(&s->as.conditional.then_branch,ind+2);printf("%*selse\n",ind,"");dump_block(&s->as.conditional.else_branch,ind+2);break;
 case AST_STMT_WHILE:printf("while ");dump_expr(s->as.loop.condition);puts("");dump_block(&s->as.loop.body,ind+2);break;}}}
int main(int c,char**v){(void)c;FILE*f=fopen(v[1],"r");Scanner s;scanner_init(&s,f);AstProgram p={0};ErrorCode e=parser_parse(scanner_next,&s,&p);
 if(e==ERR_OK){for(AstFunction*fn=p.functions;fn;fn=fn->next){printf("%sdef %s\n",fn->header.is_main?"@main ":"",fn->header.name);dump_block(&fn->body,2);}}
 ast_program_free(&p);scanner_destroy(&s);fclose(f);printf("RC=%d\n",e);return e;}
