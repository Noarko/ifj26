/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser.c
 * Popis: Syntaktická analýza rekurzivním sestupem.
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "parser.h"

#include <stdlib.h>
#include <string.h>

typedef TokenStream Parser;

/** Reads one token and propagates any error from the source. */
static ErrorCode advance(Parser *parser) {
  return token_stream_advance(parser);
}

/** Checks the lookahead and advances only if it matches. */
static ErrorCode consume(Parser *parser, ParserTokenKind kind) {
  if (parser->current.kind != kind)
    return ERR_SYNTAX;
  return advance(parser);
}

/** Moves to the next token that is not a logical line ending. */
static ErrorCode skip_line_endings(Parser *parser) {
  while (parser->current.kind == PARSER_TOKEN_EOL) {
    ErrorCode error = advance(parser);
    if (error != ERR_OK)
      return error;
  }
  return ERR_OK;
}

/** Copies the identifier before the source can reuse its text buffer. */
static ErrorCode parse_identifier(Parser *parser, char **out) {
  if (parser->current.kind != PARSER_TOKEN_IDENTIFIER)
    return ERR_SYNTAX;
  const char *text = parser->current.text;
  if (text == NULL)
    return ERR_INTERNAL;
  size_t size = strlen(text) + 1;
  *out = malloc(size);
  if (*out == NULL)
    return ERR_INTERNAL;
  memcpy(*out, text, size);
  return advance(parser);
}

/** Recognizes a type annotation in the base language. */
static ErrorCode parse_type(Parser *parser, AstType *out) {
  switch (parser->current.kind) {
  case PARSER_TOKEN_INT:
    *out = AST_TYPE_INT;
    break;
  case PARSER_TOKEN_DOUBLE:
    *out = AST_TYPE_DOUBLE;
    break;
  case PARSER_TOKEN_STRING:
    *out = AST_TYPE_STRING;
    break;
  case PARSER_TOKEN_UNIT:
    *out = AST_TYPE_UNIT;
    break;
  default:
    return ERR_SYNTAX;
  }
  return advance(parser);
}

/** Reads the prescribed import on its own logical line. */
static ErrorCode parse_prolog(Parser *parser) {
  ErrorCode error = skip_line_endings(parser);
  if (error != ERR_OK)
    return error;
  error = consume(parser, PARSER_TOKEN_IMPORT);
  if (error != ERR_OK)
    return error;
  if (parser->current.kind != PARSER_TOKEN_IDENTIFIER ||
      parser->current.text == NULL ||
      strcmp(parser->current.text, "ifj26") != 0)
    return ERR_SYNTAX;
  if ((error = advance(parser)) != ERR_OK ||
      (error = consume(parser, PARSER_TOKEN_DOT)) != ERR_OK ||
      (error = consume(parser, PARSER_TOKEN_STAR)) != ERR_OK ||
      (error = consume(parser, PARSER_TOKEN_EOL)) != ERR_OK)
    return error;
  return skip_line_endings(parser);
}

/** Reads a parenthesized parameter list in source order. */
static ErrorCode parse_parameters(Parser *parser, AstParameter **tail) {
  ErrorCode error = consume(parser, PARSER_TOKEN_LPAREN);
  if (error != ERR_OK)
    return error;
  if (parser->current.kind == PARSER_TOKEN_RPAREN)
    return advance(parser);

  for (;;) {
    AstParameter *parameter = malloc(sizeof(*parameter));
    if (parameter == NULL)
      return ERR_INTERNAL;
    *parameter = (AstParameter){0};
    *tail = parameter;
    tail = &parameter->next;

    if ((error = parse_identifier(parser, &parameter->name)) != ERR_OK ||
        (error = consume(parser, PARSER_TOKEN_COLON)) != ERR_OK ||
        (error = parse_type(parser, &parameter->type)) != ERR_OK)
      return error;
    if (parser->current.kind != PARSER_TOKEN_COMMA)
      return consume(parser, PARSER_TOKEN_RPAREN);
    error = advance(parser);
    if (error != ERR_OK)
      return error;
    if (parser->current.kind == PARSER_TOKEN_RPAREN) {
      if (!parser->current.preceded_by_line_break)
        return ERR_SYNTAX;
      return advance(parser);
    }
  }
}

/** Reads the first function header and leaves the body for a later step. */
static ErrorCode parse_function_header(Parser *parser,
                                       AstFunctionHeader *header) {
  ErrorCode error;
  if (parser->current.kind == PARSER_TOKEN_MAIN) {
    header->is_main = true;
    if ((error = advance(parser)) != ERR_OK ||
        (error = skip_line_endings(parser)) != ERR_OK)
      return error;
  }
  if ((error = consume(parser, PARSER_TOKEN_DEF)) != ERR_OK ||
      (error = parse_identifier(parser, &header->name)) != ERR_OK ||
      (error = parse_parameters(parser, &header->parameters)) != ERR_OK)
    return error;

  if (parser->current.kind == PARSER_TOKEN_COLON) {
    if ((error = advance(parser)) != ERR_OK ||
        (error = parse_type(parser, &header->return_type)) != ERR_OK)
      return error;
  }
  // The source has already delivered '=', so don't fetch the first body token.
  return parser->current.kind == PARSER_TOKEN_EQUAL ? ERR_OK : ERR_SYNTAX;
}

/** Builds a header while retaining the shared lookahead for the next stage. */
ErrorCode parser_parse_prefix_stream(TokenStream *parser,
                                     AstFunctionHeader *out) {
  if (parser == NULL || out == NULL || parser->next == NULL)
    return ERR_INTERNAL;
  if (parser->error != ERR_OK)
    return parser->error;
  if (!parser->started)
    return ERR_INTERNAL;
  AstFunctionHeader header = {0};

  ErrorCode error = parse_prolog(parser);
  if (error == ERR_OK)
    error = parse_function_header(parser, &header);
  if (error != ERR_OK) {
    ast_function_header_free(&header);
    return error;
  }
  *out = header;
  return ERR_OK;
}

/** Preserves the source-callback API of the first parser milestone. */
ErrorCode parser_parse_prefix(ParserTokenSource next, void *context,
                              AstFunctionHeader *out) {
  if (next == NULL || out == NULL)
    return ERR_INTERNAL;
  TokenStream stream;
  ErrorCode error = token_stream_init(&stream, next, context);
  if (error != ERR_OK)
    return error;
  return parser_parse_prefix_stream(&stream, out);
}
