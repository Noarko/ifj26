/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser.c
 * Popis: Vstup parseru, prolog, hlavičky funkcí a globální deklarace.
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 * AI (Codex), nemám přesný prompt, protože šlo o delší konverzaci o tom jak
 * logicky rozdělit parser a on mi ho pak rozdělil
 *
 * AI (Codex) - po celou dobu implementace jsem ho aktivně používal jako rádce,
 * vysvětlovače a pro review kódu
 */

#include "parser_internal.h"

#include <stdlib.h>
#include <string.h>

/** Zkopíruje identifikátor pro AST a pak jej spotřebuje. I při chybě advance
 * už kopie patří volajícímu uzlu, který ji při úklidu uvolní. */
ErrorCode parser_read_identifier(TokenStream *tokens, char **out) {
  if (tokens->current.kind == TOKEN_WILDCARD)
    return ERR_LEXICAL;
  if (tokens->current.kind != TOKEN_IDENTIFIER) {
    return ERR_SYNTAX;
  }
  if (tokens->current.text == NULL) {
    return ERR_INTERNAL;
  }
  size_t size = strlen(tokens->current.text) + 1;
  *out = malloc(size);
  if (*out == NULL) {
    return ERR_INTERNAL;
  }
  memcpy(*out, tokens->current.text, size);
  return advance(tokens);
}

/** Na začátku programu musí být přesně import ifj26.* na vlastním řádku. */
static ErrorCode parse_prolog(TokenStream *tokens) {
  ErrorCode error = expect(tokens, TOKEN_IMPORT);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind != TOKEN_IDENTIFIER ||
      tokens->current.text == NULL ||
      strcmp(tokens->current.text, "ifj26") != 0) {
    return ERR_SYNTAX;
  }
  error = advance(tokens);
  if (error != ERR_OK) {
    return error;
  }
  error = expect(tokens, TOKEN_DOT);
  if (error != ERR_OK) {
    return error;
  }
  error = expect(tokens, TOKEN_STAR);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind != TOKEN_EOL && tokens->current.kind != TOKEN_EOF) {
    return ERR_SYNTAX;
  }
  return skip_line_endings(tokens);
}

/** Čte všechny skupiny parametrů. Prázdné () má vlastní skupinu,
 * kdežto hlavička bez závorek ponechá seznam skupin prázdný. */
static ErrorCode parse_parameter_groups(Parser *parser,
                                        AstFunctionHeader *header) {
  TokenStream *tokens = &parser->tokens;
  AstParameter *last_parameter = NULL;
  AstListGroup **group = &header->parameter_groups;
  while (tokens->current.kind == TOKEN_LPAREN) {
    // Vstupní funkce zachovává tvar s právě jedním seznamem.
    if (header->is_main && group != &header->parameter_groups)
      return ERR_SYNTAX;
    *group = calloc(1, sizeof(**group));
    if (*group == NULL)
      return ERR_INTERNAL;
    ErrorCode error = advance(tokens);
    if (error == ERR_OK)
      error = parser_read_parameter_items(parser, &header->parameters,
                                          &last_parameter, &(*group)->count);
    if (error != ERR_OK)
      return error;
    group = &(*group)->next;
  }
  if (header->is_main && header->parameter_groups == NULL)
    return ERR_SYNTAX;
  return ERR_OK;
}

/** Přečte hlavičku funkce nebo metody na dané úrovni odsazení. */
static ErrorCode parse_function_header(Parser *parser, size_t indentation,
                                       AstFunctionHeader *header) {
  TokenStream *tokens = &parser->tokens;
  ErrorCode error;
  if (tokens->current.kind == TOKEN_MAIN) {
    if (indentation != 0)
      return ERR_SYNTAX;
    header->is_main = true;
    error = advance(tokens);
    if (error != ERR_OK) {
      return error;
    }
    error = skip_line_endings(tokens);
    if (error != ERR_OK) {
      return error;
    }
  }
  // Platí i pro def na samostatném řádku za anotací @main.
  if (tokens->current.indentation != indentation) {
    return ERR_SYNTAX;
  }
  error = expect(tokens, TOKEN_DEF);
  if (error != ERR_OK) {
    return error;
  }
  error = parser_read_identifier(tokens, &header->name);
  if (error != ERR_OK) {
    return error;
  }
  error = parse_parameter_groups(parser, header);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind == TOKEN_COLON) {
    error = advance(tokens);
    if (error != ERR_OK) {
      return error;
    }
    error = parser_read_type(parser, &header->return_type,
                             &header->return_type_syntax);
    if (error != ERR_OK) {
      return error;
    }
  }
  return expect(tokens, TOKEN_EQUAL);
}

/** Uloží výrazové i odsazené tělo funkce ve stejném AstBlock. */
static ErrorCode parse_function(Parser *parser, size_t indentation,
                                AstFunction *function) {
  TokenStream *tokens = &parser->tokens;
  function->location = current_location(tokens);
  ErrorCode error =
      parse_function_header(parser, indentation, &function->header);
  if (error != ERR_OK)
    return error;
  if (tokens->current.kind == TOKEN_EOL)
    return parser_read_block(parser, indentation, &function->body);

  function->single_line_body = true;
  error = parser_read_expression_body(parser, &function->body);
  return error == ERR_OK ? finish_logical_line(tokens) : error;
}

/** Přečte příjemce extension a jednu metodu na témže řádku nebo skupinu
 * metod na společném odsazení pod hlavičkou. */
static ErrorCode parse_extension(Parser *parser, AstTopLevel *declaration) {
  TokenStream *tokens = &parser->tokens;
  AstParameter *receiver = calloc(1, sizeof(*receiver));
  if (receiver == NULL)
    return ERR_INTERNAL;
  declaration->as.extension.receiver = receiver;
  ErrorCode error = advance(tokens);
  if (error == ERR_OK)
    error = expect(tokens, TOKEN_LPAREN);
  if (error == ERR_OK)
    error = parser_read_parameter(parser, receiver);
  if (error == ERR_OK)
    error = expect(tokens, TOKEN_RPAREN);
  if (error == ERR_OK && tokens->current.kind == TOKEN_DEF) {
    AstFunction *method = ast_function_new();
    if (method == NULL)
      return ERR_INTERNAL;
    declaration->as.extension.methods = method;
    return parse_function(parser, tokens->current.indentation, method);
  }
  if (error == ERR_OK)
    error = expect(tokens, TOKEN_EOL);
  if (error == ERR_OK)
    error = skip_line_endings(tokens);
  if (error != ERR_OK)
    return error;
  if (!tokens->current.starts_logical_line || tokens->current.indentation == 0)
    return ERR_SYNTAX;

  size_t indentation = tokens->current.indentation;
  AstFunction **tail = &declaration->as.extension.methods;
  do {
    if (tokens->current.kind != TOKEN_DEF ||
        !tokens->current.starts_logical_line ||
        tokens->current.indentation != indentation)
      return ERR_SYNTAX;
    AstFunction *method = ast_function_new();
    if (method == NULL)
      return ERR_INTERNAL;
    *tail = method;
    tail = &method->next;
    error = parse_function(parser, indentation, method);
    if (error != ERR_OK)
      return error;
  } while (tokens->current.kind != TOKEN_EOF &&
           tokens->current.indentation != 0);
  return ERR_OK;
}

/** Čte jméno a typ aliasu, nebo jméno a atributy datové třídy. */
static ErrorCode parse_type_declaration(Parser *parser,
                                        AstTopLevel *declaration) {
  TokenStream *tokens = &parser->tokens;
  ErrorCode error = advance(tokens);
  if (error == ERR_OK && declaration->kind == AST_TOP_CASE_CLASS)
    error = expect(tokens, TOKEN_CLASS);
  if (error == ERR_OK)
    error = parser_read_identifier(tokens, &declaration->name);
  if (error != ERR_OK)
    return error;

  if (declaration->kind == AST_TOP_TYPE_ALIAS) {
    error = expect(tokens, TOKEN_EQUAL);
    if (error == ERR_OK)
      error = parser_read_type_tree(parser, &declaration->as.alias);
    if (error == ERR_OK && declaration->as.alias->kind != AST_TYPE_SYNTAX_UNION)
      return ERR_SYNTAX;
  } else {
    AstParameter *last_parameter = NULL;
    size_t count = 0;
    error = expect(tokens, TOKEN_LPAREN);
    if (error == ERR_OK)
      error = parser_read_parameter_items(parser, &declaration->as.attributes,
                                          &last_parameter, &count);
  }
  if (error != ERR_OK)
    return error;
  if (tokens->current.kind != TOKEN_EOL && tokens->current.kind != TOKEN_EOF)
    return ERR_SYNTAX;
  return skip_line_endings(tokens);
}

/** Přidá deklaraci rozšíření na konec seznamu podle zdrojového pořadí. */
static ErrorCode parse_top_level(Parser *parser, AstProgram *program) {
  TokenStream *tokens = &parser->tokens;
  AstTopLevelKind kind;
  switch (tokens->current.kind) {
  case TOKEN_TYPE:
    kind = AST_TOP_TYPE_ALIAS;
    break;
  case TOKEN_CASE:
    kind = AST_TOP_CASE_CLASS;
    break;
  case TOKEN_EXTENSION:
    kind = AST_TOP_EXTENSION;
    break;
  default:
    return ERR_SYNTAX;
  }
  AstTopLevel *declaration = calloc(1, sizeof(*declaration));
  if (declaration == NULL)
    return ERR_INTERNAL;
  declaration->kind = kind;
  declaration->location = current_location(tokens);
  if (program->last_declaration == NULL)
    program->declarations = declaration;
  else
    program->last_declaration->next = declaration;
  program->last_declaration = declaration;
  if (kind == AST_TOP_EXTENSION)
    return parse_extension(parser, declaration);
  return parse_type_declaration(parser, declaration);
}

/** Po prologu následují funkce a další deklarace na nejvyšší úrovni. */
static ErrorCode parse_program(Parser *parser, AstProgram *program) {
  TokenStream *tokens = &parser->tokens;
  ErrorCode error = skip_line_endings(tokens);
  if (error != ERR_OK) {
    return error;
  }
  // Před prologem specifikace dovoluje bílé znaky, včetně počátečních mezer.
  error = parse_prolog(tokens);
  if (error != ERR_OK) {
    return error;
  }

  while (tokens->current.kind != TOKEN_EOF) {
    if (!tokens->current.starts_logical_line ||
        tokens->current.indentation != 0) {
      return ERR_SYNTAX;
    }
    if (tokens->current.kind != TOKEN_DEF &&
        tokens->current.kind != TOKEN_MAIN) {
      error = parse_top_level(parser, program);
      if (error != ERR_OK)
        return error;
      continue;
    }
    AstFunction *function = ast_function_new();
    if (function == NULL) {
      return ERR_INTERNAL;
    }
    error = parse_function(parser, 0, function);
    if (error != ERR_OK) {
      ast_function_free(function);
      return error;
    }
    error = ast_program_add_function(program, function);
    if (error != ERR_OK) {
      ast_function_free(function);
      return error;
    }
  }
  return ERR_OK;
}

/** Sestaví AST v místním programu. Při chybě uvolní rozpracovaný strom
 * i údaje o průchodu. Při úspěchu předá dokončený strom do out. */
ErrorCode parser_parse(TokenSource next, void *context, AstProgram *out) {
  if (next == NULL || out == NULL || out->functions != NULL ||
      out->last_function != NULL || out->function_count != 0 ||
      out->declarations != NULL || out->last_declaration != NULL) {
    return ERR_INTERNAL;
  }
  Parser parser = {0};
  AstProgram program = {0};
  ErrorCode error = token_stream_init(&parser.tokens, next, context);
  if (error == ERR_OK)
    error = parse_program(&parser, &program);
  if (error == ERR_OK)
    error = parser_check_type_names(parser.type_names, &program);
  parser_free_type_names(parser.type_names);
  token_stream_destroy(&parser.tokens);
  if (error != ERR_OK) {
    ast_program_free(&program);
    return error;
  }
  *out = program;
  return ERR_OK;
}
