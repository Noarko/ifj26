/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser.h
 * Popis: Syntaktická analýza rekurzivním sestupem.
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "token.h"

// Compatibility with the first parser milestone; new modules use Token names.
typedef TokenKind ParserTokenKind;
typedef Token ParserToken;
typedef TokenSource ParserTokenSource;
#define PARSER_TOKEN_EOF TOKEN_EOF
#define PARSER_TOKEN_EOL TOKEN_EOL
#define PARSER_TOKEN_IMPORT TOKEN_IMPORT
#define PARSER_TOKEN_IDENTIFIER TOKEN_IDENTIFIER
#define PARSER_TOKEN_DOT TOKEN_DOT
#define PARSER_TOKEN_STAR TOKEN_STAR
#define PARSER_TOKEN_MAIN TOKEN_MAIN
#define PARSER_TOKEN_DEF TOKEN_DEF
#define PARSER_TOKEN_LPAREN TOKEN_LPAREN
#define PARSER_TOKEN_RPAREN TOKEN_RPAREN
#define PARSER_TOKEN_COLON TOKEN_COLON
#define PARSER_TOKEN_COMMA TOKEN_COMMA
#define PARSER_TOKEN_EQUAL TOKEN_EQUAL
#define PARSER_TOKEN_INT TOKEN_INT
#define PARSER_TOKEN_DOUBLE TOKEN_DOUBLE
#define PARSER_TOKEN_STRING TOKEN_STRING
#define PARSER_TOKEN_UNIT TOKEN_UNIT

/** Parses the prolog and the first function header up to and including '='.
 * On success, fills an empty header owned by the caller; on error, leaves it
 * unchanged. No token after '=' is read. */
ErrorCode parser_parse_prefix(ParserTokenSource next, void *context,
                              AstFunctionHeader *out);

/** Reads from an initialized stream and leaves current on '=' on success.
 * Advance into the body and handle its layout before calling expr_parse on
 * that same stream at the first token of an expression.
 * This milestone still parses only the prolog and the first function header. */
ErrorCode parser_parse_prefix_stream(TokenStream *stream,
                                     AstFunctionHeader *out);

#endif // PARSER_H
