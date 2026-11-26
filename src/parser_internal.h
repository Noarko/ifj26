/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser_internal.h
 * Popis: Soukromé rozhraní modulů syntaktické analýzy.
 * Autoři: Marek Drábek (xdrabem00)
 *
 * AI (Codex), nemám přesný prompt, protože šlo o delší konverzaci o tom jak
 * logicky rozdělit parser a on mi ho pak rozdělil
 *
 * AI (Codex) - po celou dobu implementace jsem ho aktivně používal jako rádce,
 * vysvětlovače a pro review kódu
 */

#ifndef PARSER_INTERNAL_H
#define PARSER_INTERNAL_H

#include "parser.h"

typedef struct ParsedTypeName ParsedTypeName;

/** Stav jednoho průchodu včetně tokenů a odkazů na pojmenované typy. */
typedef struct {
  TokenStream tokens;
  ParsedTypeName *type_names;
} Parser;

/** Spotřebuje aktuální token a načte další, případně předá chybu zdroje. */
static inline ErrorCode advance(TokenStream *tokens) {
  return token_stream_advance(tokens);
}

/** Spotřebuje token požadovaného druhu. Při neshodě vrátí ERR_SYNTAX. */
static inline ErrorCode expect(TokenStream *tokens, TokenKind kind) {
  if (tokens->current.kind != kind) {
    return ERR_SYNTAX;
  }
  return advance(tokens);
}

/** Přeskočí EOL a ponechá první token dalšího řádku včetně jeho odsazení. */
static inline ErrorCode skip_line_endings(TokenStream *tokens) {
  while (tokens->current.kind == TOKEN_EOL) {
    ErrorCode error = advance(tokens);
    if (error != ERR_OK) {
      return error;
    }
  }
  return ERR_OK;
}

/** Uzavře logický řádek. Výraz s odsazeným blokem už mohl spotřebovat EOL
 * a ponechat první token dalšího řádku jako current. */
static inline ErrorCode finish_logical_line(TokenStream *tokens) {
  if (tokens->current.starts_logical_line || tokens->current.kind == TOKEN_EOF)
    return ERR_OK;
  if (tokens->current.kind != TOKEN_EOL)
    return ERR_SYNTAX;
  return skip_line_endings(tokens);
}

/** Vrátí pozici aktuálního tokenu před případným posunem proudu. */
static inline AstLocation current_location(const TokenStream *tokens) {
  return (AstLocation){tokens->current.line, tokens->current.column};
}

/** Zkopíruje a spotřebuje identifikátor. Kopii přebírá volající. */
ErrorCode parser_read_identifier(TokenStream *tokens, char **out);

/** Přečte neprázdné odsazené tělo od úvodního konce řádku. */
ErrorCode parser_read_block(Parser *parser, size_t parent_indentation,
                            AstBlock *block);

/** Přečte výrazové tělo a uloží ho jako jediný příkaz bloku. */
ErrorCode parser_read_expression_body(Parser *parser, AstBlock *body);

/** Přečte typ včetně sjednocení a funkčních typů. Výstup vlastní volající. */
ErrorCode parser_read_type_tree(Parser *parser, AstTypeSyntax **out);

/** Přečte anotaci a u jednoduchého typu doplní i jeho hodnotu AstType. */
ErrorCode parser_read_type(Parser *parser, AstType *primitive,
                           AstTypeSyntax **syntax);

/** Načte jedno jméno s povinným typem, například příjemce extension. */
ErrorCode parser_read_parameter(Parser *parser, AstParameter *parameter);

/** Přečte jednu skupinu až po uzavírací závorku. parameters je začátek
 * společného seznamu a last_parameter jeho konec i pro další skupinu. */
ErrorCode parser_read_parameter_items(Parser *parser, AstParameter **parameters,
                                      AstParameter **last_parameter,
                                      size_t *count);

/** Po načtení programu ověří odkazy na pojmenované typy. */
ErrorCode parser_check_type_names(const ParsedTypeName *use,
                                  const AstProgram *program);

/** Uvolní záznamy odkazů. Samotná jména vlastní AST. */
void parser_free_type_names(ParsedTypeName *use);

#endif // PARSER_INTERNAL_H
