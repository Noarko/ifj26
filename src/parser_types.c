/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser_types.c
 * Popis: Čtení typových anotací a typovaných parametrů.
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Funkce převzaté z parser.c.
 * AI (Codex), nemám přesný prompt, protože šlo o delší konverzaci o tom jak
 * logicky rozdělit parser a on mi ho pak rozdělil
 *
 * AI (Codex) - po celou dobu implementace jsem ho aktivně používal jako rádce,
 * vysvětlovače a pro review kódu
 */

#include "parser_internal.h"

#include <stdlib.h>
#include <string.h>

/** Výskyt pojmenovaného typu s textem vlastněným stromem. */
struct ParsedTypeName {
  const char *name;
  struct ParsedTypeName *next;
};

/** Typy dostupné zároveň přes původní pole AST. */
static AstType primitive_type(TokenKind kind) {
  switch (kind) {
  case TOKEN_INT:
    return AST_TYPE_INT;
  case TOKEN_DOUBLE:
    return AST_TYPE_DOUBLE;
  case TOKEN_STRING:
    return AST_TYPE_STRING;
  case TOKEN_UNIT:
    return AST_TYPE_UNIT;
  case TOKEN_BOOLEAN:
    return AST_TYPE_BOOLEAN;
  default:
    return AST_TYPE_UNSPECIFIED;
  }
}

/** Uloží jméno typu do předaného stavu parseru. Zkontroluje se až po načtení
 * globálních deklarací, takže může odkazovat i na pozdější definici. */
static ErrorCode parse_named_type(Parser *parser, AstTypeSyntax *type) {
  TokenStream *tokens = &parser->tokens;
  type->kind = AST_TYPE_SYNTAX_NAMED;
  ErrorCode error = parser_read_identifier(tokens, &type->as.name);
  if (error != ERR_OK)
    return error;
  ParsedTypeName *use = malloc(sizeof(*use));
  if (use == NULL)
    return ERR_INTERNAL;
  *use = (ParsedTypeName){.name = type->as.name, .next = parser->type_names};
  parser->type_names = use;
  return ERR_OK;
}

/** Přečte vstupní typy v závorkách a případný výsledek za =>.
 * Bez šipky smí závorka uzavírat pouze jeden typ. */
static ErrorCode parse_function_type(Parser *parser, AstTypeSyntax **out) {
  TokenStream *tokens = &parser->tokens;
  AstTypeSyntax *type = *out;
  type->kind = AST_TYPE_SYNTAX_FUNCTION;
  ErrorCode error = advance(tokens);
  AstTypeSyntax **tail = &type->as.function.parameters;
  if (error == ERR_OK && tokens->current.kind != TOKEN_RPAREN) {
    for (;;) {
      error = parser_read_type_tree(parser, tail);
      if (error != ERR_OK || tokens->current.kind != TOKEN_COMMA)
        break;
      tail = &(*tail)->next;
      error = advance(tokens);
      if (error != ERR_OK || (tokens->current.kind == TOKEN_RPAREN &&
                              tokens->current.preceded_by_line_break))
        break;
    }
  }
  if (error == ERR_OK)
    error = expect(tokens, TOKEN_RPAREN);
  if (error != ERR_OK)
    return error;
  if (tokens->current.kind != TOKEN_ARROW) {
    // U seskupeného typu ponecháme ve stromu jen jeho obsah.
    AstTypeSyntax *only = type->as.function.parameters;
    if (only == NULL || only->next != NULL)
      return ERR_SYNTAX;
    *out = only;
    free(type);
    return ERR_OK;
  }
  error = advance(tokens);
  if (error == ERR_OK)
    error = parser_read_type_tree(parser, &type->as.function.result);
  return error;
}

/** Přečte jednoduchou anotaci, parametrizovaný List nebo funkční typ. */
static ErrorCode parse_type_atom(Parser *parser, AstTypeSyntax **out) {
  TokenStream *tokens = &parser->tokens;
  AstTypeSyntax *type = calloc(1, sizeof(*type));
  if (type == NULL)
    return ERR_INTERNAL;
  *out = type;
  type->location = current_location(tokens);
  AstType primitive = primitive_type(tokens->current.kind);
  if (primitive != AST_TYPE_UNSPECIFIED) {
    type->as.primitive = primitive;
    return advance(tokens);
  }
  switch (tokens->current.kind) {
  case TOKEN_IDENTIFIER:
    return parse_named_type(parser, type);
  case TOKEN_LIST: {
    type->kind = AST_TYPE_SYNTAX_LIST;
    ErrorCode error = advance(tokens);
    if (error == ERR_OK)
      error = expect(tokens, TOKEN_LBRACKET);
    if (error == ERR_OK)
      error = parser_read_type_tree(parser, &type->as.element);
    if (error == ERR_OK)
      error = expect(tokens, TOKEN_RBRACKET);
    return error;
  }
  case TOKEN_LPAREN:
    return parse_function_type(parser, out);
  default:
    return ERR_SYNTAX;
  }
}

/** Přečte typovou anotaci a postupně spojuje členy oddělené znakem |.
 * Rozpracovaný výsledek je vždy připojen k rodiči kvůli úklidu po chybě. */
ErrorCode parser_read_type_tree(Parser *parser, AstTypeSyntax **out) {
  TokenStream *tokens = &parser->tokens;
  ErrorCode error = parse_type_atom(parser, out);
  while (error == ERR_OK && tokens->current.kind == TOKEN_PIPE) {
    AstTypeSyntax *type = calloc(1, sizeof(*type));
    if (type == NULL)
      return ERR_INTERNAL;
    type->kind = AST_TYPE_SYNTAX_UNION;
    type->location = (*out)->location;
    type->as.members.left = *out;
    *out = type;
    error = advance(tokens);
    if (error == ERR_OK)
      error = parse_type_atom(parser, &type->as.members.right);
  }
  return error;
}

/** Zapíše typovou anotaci do stromu. U jednoduchého typu doplní také
 * dosavadní pole AstType pro další části překladače. */
ErrorCode parser_read_type(Parser *parser, AstType *primitive,
                           AstTypeSyntax **syntax) {
  ErrorCode error = parser_read_type_tree(parser, syntax);
  if (error == ERR_OK && (*syntax)->kind == AST_TYPE_SYNTAX_PRIMITIVE)
    *primitive = (*syntax)->as.primitive;
  return error;
}

/** Načte jméno a povinnou typovou anotaci. Oba údaje vlastní parametr. */
ErrorCode parser_read_parameter(Parser *parser, AstParameter *parameter) {
  TokenStream *tokens = &parser->tokens;
  ErrorCode error = parser_read_identifier(tokens, &parameter->name);
  if (error == ERR_OK)
    error = expect(tokens, TOKEN_COLON);
  if (error == ERR_OK)
    error = parser_read_type(parser, &parameter->type, &parameter->type_syntax);
  return error;
}

/** Připojí parametry jedné skupiny za poslední položku společného seznamu.
 * Počet položek v count patří jen právě čtené skupině. */
ErrorCode parser_read_parameter_items(Parser *parser, AstParameter **parameters,
                                      AstParameter **last_parameter,
                                      size_t *count) {
  TokenStream *tokens = &parser->tokens;
  while (tokens->current.kind != TOKEN_RPAREN) {
    AstParameter *parameter = calloc(1, sizeof(*parameter));
    if (parameter == NULL)
      return ERR_INTERNAL;
    // Uzel připojíme před čtením anotace, aby ho AST uklidil i při chybě.
    if (*last_parameter == NULL)
      *parameters = parameter;
    else
      (*last_parameter)->next = parameter;
    *last_parameter = parameter;
    ++*count;
    ErrorCode error = parser_read_parameter(parser, parameter);
    if (error != ERR_OK)
      return error;

    if (tokens->current.kind != TOKEN_COMMA) {
      break;
    }
    error = advance(tokens);
    if (error != ERR_OK) {
      return error;
    }
    // Koncová čárka je povolena jen při fyzickém LF před ')'.
    if (tokens->current.kind == TOKEN_RPAREN &&
        !tokens->current.preceded_by_line_break) {
      return ERR_SYNTAX;
    }
  }
  return expect(tokens, TOKEN_RPAREN);
}

/** Porovná použitá jména typů s dokončeným seznamem globálních deklarací.
 * Kontrola po načtení celého programu dovolí odkaz na pozdější deklaraci. */
ErrorCode parser_check_type_names(const ParsedTypeName *use,
                                  const AstProgram *program) {
  for (; use != NULL; use = use->next) {
    const AstTopLevel *declaration = program->declarations;
    while (declaration != NULL && (declaration->name == NULL ||
                                   strcmp(declaration->name, use->name) != 0))
      declaration = declaration->next;
    if (declaration == NULL)
      return ERR_UNDEFINED;
  }
  return ERR_OK;
}

/** Zahodí seznam výskytů. Texty jmen stále vlastní AST. */
void parser_free_type_names(ParsedTypeName *use) {
  while (use != NULL) {
    ParsedTypeName *next = use->next;
    free(use);
    use = next;
  }
}
