/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser_body.c
 * Popis: Čtení těl funkcí, příkazů, bloků a složených výrazů.
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Funkce převzaté z parser.c.
 * AI (Codex), nemám přesný prompt, protože šlo o delší konverzaci o tom jak
 * logicky rozdělit parser a on mi ho pak rozdělil
 *
 * AI (Codex) - po celou dobu implementace jsem ho aktivně používal jako rádce,
 * vysvětlovače a pro review kódu
 */

#include "expr.h"
#include "parser_internal.h"

#include <stdlib.h>
#include <string.h>

/* Příkazy a výrazy používají společný proud tokenů. Analyzátor v expr.c
 * zpracuje operátory a tento modul mu dodá celé operandy. */

/* Operandy mohou obsahovat výrazy i bloky, které opět čtou příkazy. */
static ErrorCode parse_expression(Parser *parser, AstExpr **out);
static ErrorCode parse_conditional(Parser *parser, size_t indentation,
                                   bool needs_else,
                                   AstConditional *conditional);

/** Vytvoří uzel na pozici aktuálního tokenu. */
static AstExpr *expression_at(TokenStream *tokens, AstExprKind kind) {
  AstExpr *expression = ast_expr_new(kind);
  if (expression != NULL)
    expression->location = current_location(tokens);
  return expression;
}

/** Uloží jednořádkový výraz shodně s posledním příkazem bloku. */
ErrorCode parser_read_expression_body(Parser *parser, AstBlock *body) {
  TokenStream *tokens = &parser->tokens;
  AstStatement *statement = ast_statement_new(AST_STMT_EXPRESSION);
  if (statement == NULL)
    return ERR_INTERNAL;
  statement->location = current_location(tokens);
  ErrorCode error = ast_block_add_statement(body, statement);
  if (error != ERR_OK) {
    ast_statement_free(statement);
    return error;
  }
  return parse_expression(parser, &statement->as.expression);
}

/** Uloží argumenty zleva doprava a zachová počet položek v každé skupině.
 * Skupinu připojí před čtením argumentů, aby se zachovalo i prázdné (). */
static ErrorCode parse_argument_groups(Parser *parser, AstExpr *call) {
  TokenStream *tokens = &parser->tokens;
  AstListGroup **tail = &call->as.call.groups;
  do {
    AstListGroup *group = calloc(1, sizeof(*group));
    if (group == NULL)
      return ERR_INTERNAL;
    *tail = group;
    tail = &group->next;

    ErrorCode error = advance(tokens);
    while (error == ERR_OK && tokens->current.kind != TOKEN_RPAREN) {
      AstExpr *argument = NULL;
      error = parse_expression(parser, &argument);
      if (error != ERR_OK)
        return error;
      error = ast_expr_call_add_argument(call, argument);
      if (error != ERR_OK) {
        ast_expr_free(argument);
        return error;
      }
      ++group->count;
      if (tokens->current.kind != TOKEN_COMMA)
        break;
      error = advance(tokens);
      if (error == ERR_OK && tokens->current.kind == TOKEN_RPAREN &&
          !tokens->current.preceded_by_line_break)
        return ERR_SYNTAX;
    }
    if (error == ERR_OK)
      error = expect(tokens, TOKEN_RPAREN);
    if (error != ERR_OK)
      return error;
  } while (tokens->current.kind == TOKEN_LPAREN);
  return ERR_OK;
}

/** Rozšíří již přečtený výraz o volání. Přímé volání nese jméno funkce,
 * zatímco volání členu nebo jiného výrazu uchová volaný podstrom. */
static ErrorCode parse_call_suffix(Parser *parser, AstExpr **out) {
  AstExpr *callee = *out;
  bool named = callee->kind == AST_EXPR_IDENTIFIER;
  AstExpr *call =
      named ? ast_expr_call(callee->as.text) : ast_expr_new(AST_EXPR_APPLY);
  if (call == NULL)
    return ERR_INTERNAL;
  call->location = callee->location;
  if (named)
    ast_expr_free(callee);
  else
    call->as.call.callee = callee;
  *out = call;
  return parse_argument_groups(parser, call);
}

/** Přečte navazující volání a přístupy k členům jako jeden operand.
 * Rozpracovaný řetězec zůstává v out i při chybě a uklidí jej volající. */
static ErrorCode parse_postfix(Parser *parser, AstExpr **out) {
  TokenStream *tokens = &parser->tokens;
  while (!tokens->current.starts_logical_line) {
    ErrorCode error;
    if (tokens->current.kind == TOKEN_DOT) {
      AstExpr *member = ast_expr_new(AST_EXPR_MEMBER);
      if (member == NULL)
        return ERR_INTERNAL;
      member->location = (*out)->location;
      member->as.member.receiver = *out;
      *out = member;
      error = advance(tokens);
      if (error == ERR_OK)
        error = parser_read_identifier(tokens, &member->as.member.name);
    } else if (tokens->current.kind == TOKEN_LPAREN) {
      error = parse_call_suffix(parser, out);
    } else {
      break;
    }
    if (error != ERR_OK)
      return error;
  }
  return ERR_OK;
}

/** Načte parametry a tělo lambdy. U prázdného seznamu už byly obě závorky
 * spotřebovány, takže current ukazuje na šipku. */
static ErrorCode parse_lambda(Parser *parser, size_t indentation, bool empty,
                              AstExpr **out) {
  TokenStream *tokens = &parser->tokens;
  *out = expression_at(tokens, AST_EXPR_LAMBDA);
  if (*out == NULL)
    return ERR_INTERNAL;
  AstLambda *lambda = calloc(1, sizeof(*lambda));
  if (lambda == NULL)
    return ERR_INTERNAL;
  (*out)->as.lambda = lambda;
  ErrorCode error = ERR_OK;
  if (!empty) {
    AstParameter *last_parameter = NULL;
    size_t count = 0;
    error = parser_read_parameter_items(parser, &lambda->parameters,
                                        &last_parameter, &count);
  }
  if (error == ERR_OK)
    error = expect(tokens, TOKEN_ARROW);
  if (error != ERR_OK)
    return error;
  if (tokens->current.kind == TOKEN_EOL)
    return parser_read_block(parser, indentation, &lambda->body);
  return parser_read_expression_body(parser, &lambda->body);
}

/** Rozliší seskupený výraz, hodnotu () a hlavičku lambdy.
 * Za prázdnými závorkami rozhoduje šipka. U neprázdných odliší parametr
 * od běžného výrazu podle dvojtečky za prvním jménem. */
static ErrorCode parse_parenthesized(Parser *parser, AstExpr **out) {
  TokenStream *tokens = &parser->tokens;
  AstLocation location = current_location(tokens);
  size_t indentation = tokens->current.indentation;
  ErrorCode error = advance(tokens);
  if (error != ERR_OK)
    return error;
  if (tokens->current.kind == TOKEN_RPAREN) {
    error = advance(tokens);
    if (error != ERR_OK)
      return error;
    if (tokens->current.kind == TOKEN_ARROW)
      error = parse_lambda(parser, indentation, true, out);
    else {
      *out = ast_expr_unit();
      if (*out == NULL)
        return ERR_INTERNAL;
    }
  } else {
    TokenKind following = TOKEN_EOF;
    if (tokens->current.kind == TOKEN_IDENTIFIER)
      error = token_stream_peek(tokens, &following);
    if (error == ERR_OK && following == TOKEN_COLON)
      error = parse_lambda(parser, indentation, false, out);
    else if (error == ERR_OK) {
      error = parse_expression(parser, out);
      if (error == ERR_OK)
        error = expect(tokens, TOKEN_RPAREN);
    }
  }
  if (error == ERR_OK)
    (*out)->location = location;
  return error;
}

/** Uloží textové úseky a vložené výrazy v pořadí zápisu.
 * Jméno za dolarem vytvoří uzel identifikátoru a obsah složených závorek
 * zpracuje stejný analyzátor jako ostatní výrazy. */
static ErrorCode parse_interpolated(Parser *parser, AstExpr **out) {
  TokenStream *tokens = &parser->tokens;
  *out = expression_at(tokens, AST_EXPR_INTERPOLATED);
  if (*out == NULL)
    return ERR_INTERNAL;
  AstInterpolationPart **tail = &(*out)->as.interpolation;
  ErrorCode error = advance(tokens);
  while (error == ERR_OK && tokens->current.kind != TOKEN_INTERPOLATION_END) {
    AstInterpolationPart *part = calloc(1, sizeof(*part));
    if (part == NULL)
      return ERR_INTERNAL;
    *tail = part;
    tail = &part->next;
    TokenKind kind = tokens->current.kind;
    if (kind == TOKEN_INTERPOLATION_EXPRESSION) {
      error = advance(tokens);
      if (error == ERR_OK)
        error = skip_line_endings(tokens);
      if (error == ERR_OK)
        error = parse_expression(parser, &part->value);
      if (error == ERR_OK)
        error = skip_line_endings(tokens);
      if (error == ERR_OK)
        error = expect(tokens, TOKEN_INTERPOLATION_CLOSE);
    } else if (kind == TOKEN_INTERPOLATION_TEXT ||
               kind == TOKEN_INTERPOLATION_IDENTIFIER) {
      part->is_text = kind == TOKEN_INTERPOLATION_TEXT;
      const char *text = tokens->current.text;
      part->value =
          part->is_text ? ast_expr_string(text) : ast_expr_identifier(text);
      if (part->value == NULL)
        return ERR_INTERNAL;
      part->value->location = current_location(tokens);
      error = advance(tokens);
    } else {
      return ERR_SYNTAX;
    }
  }
  if (error == ERR_OK)
    error = expect(tokens, TOKEN_INTERPOLATION_END);
  return error;
}

/** Přečte celý operand pro precedenční analýzu včetně části za tečkou
 * nebo volání. Kontext nese stav parseru i sdílený proud tokenů.
 * Při chybě uklidí i částečně vytvořený podstrom. */
static ErrorCode parse_primary(void *context, AstExpr **out) {
  Parser *parser = context;
  TokenStream *tokens = &parser->tokens;
  ErrorCode error;
  switch (tokens->current.kind) {
  case TOKEN_LPAREN:
    error = parse_parenthesized(parser, out);
    break;
  case TOKEN_INTERPOLATION_START:
    error = parse_interpolated(parser, out);
    break;
  case TOKEN_IF:
    *out = expression_at(tokens, AST_EXPR_IF);
    if (*out == NULL)
      return ERR_INTERNAL;
    (*out)->as.conditional = calloc(1, sizeof(AstConditional));
    if ((*out)->as.conditional == NULL) {
      ast_expr_free(*out);
      *out = NULL;
      return ERR_INTERNAL;
    }
    error = parse_conditional(parser, tokens->current.indentation, true,
                              (*out)->as.conditional);
    break;
  case TOKEN_LIST:
    *out = ast_expr_identifier("List");
    if (*out == NULL)
      return ERR_INTERNAL;
    (*out)->location = current_location(tokens);
    error = advance(tokens);
    if (error == ERR_OK && tokens->current.kind != TOKEN_DOT &&
        tokens->current.kind != TOKEN_LPAREN)
      error = ERR_SYNTAX;
    break;
  case TOKEN_WILDCARD:
    return ERR_LEXICAL;
  default:
    error = expr_parse_term(tokens, out);
    break;
  }
  if (error == ERR_OK)
    error = parse_postfix(parser, out);
  if (error != ERR_OK) {
    ast_expr_free(*out);
    *out = NULL;
  }
  return error;
}

/** Rozpozná to, until nebo by jako oddělovač rozsahu na stejném logickém
 * řádku. Scanner je předává jako běžná jména. */
static bool at_range_word(const TokenStream *tokens, const char *word) {
  return tokens->current.kind == TOKEN_IDENTIFIER &&
         !tokens->current.starts_logical_line && tokens->current.text != NULL &&
         strcmp(tokens->current.text, word) == 0;
}

/** Připojí koncovou hodnotu k už přečtenému začátku rozsahu.
 * Krok za by čte pouze u rozsahu s to. */
static ErrorCode parse_range(Parser *parser, bool inclusive, AstExpr **out) {
  TokenStream *tokens = &parser->tokens;
  AstExpr *range = ast_expr_new(AST_EXPR_RANGE);
  if (range == NULL)
    return ERR_INTERNAL;
  range->location = (*out)->location;
  range->as.range.start = *out;
  range->as.range.inclusive = inclusive;
  *out = range;
  ErrorCode error = advance(tokens);
  if (error == ERR_OK)
    error = expr_parse_with_primary(tokens, &range->as.range.end, parse_primary,
                                    parser);
  if (error == ERR_OK && at_range_word(tokens, "by")) {
    if (!inclusive)
      return ERR_SYNTAX;
    error = advance(tokens);
    if (error == ERR_OK)
      error = expr_parse_with_primary(tokens, &range->as.range.step,
                                      parse_primary, parser);
  }
  return error;
}

/** Načte literál ve vzoru včetně záporných čísel a Unit. */
static ErrorCode parse_pattern_literal(TokenStream *tokens, AstExpr **out) {
  TokenKind kind = tokens->current.kind;
  AstLocation location = current_location(tokens);
  if (kind == TOKEN_LPAREN) {
    ErrorCode error = advance(tokens);
    if (error == ERR_OK)
      error = expect(tokens, TOKEN_RPAREN);
    if (error == ERR_OK) {
      *out = ast_expr_unit();
      if (*out == NULL)
        return ERR_INTERNAL;
      (*out)->location = location;
    }
    return error;
  }
  if (kind != TOKEN_MINUS)
    return expr_parse_term(tokens, out);
  ErrorCode error = advance(tokens);
  if (error != ERR_OK)
    return error;
  if (tokens->current.kind != TOKEN_INTEGER_LITERAL &&
      tokens->current.kind != TOKEN_DOUBLE_LITERAL)
    return ERR_SYNTAX;
  AstExpr *operand = NULL;
  error = expr_parse_term(tokens, &operand);
  if (error != ERR_OK)
    return error;
  *out = ast_expr_unary(AST_OP_NEGATE, operand);
  if (*out == NULL) {
    ast_expr_free(operand);
    return ERR_INTERNAL;
  }
  (*out)->location = location;
  return ERR_OK;
}

/** Přečte literál, zástupný vzor, typovanou vazbu nebo vzor konstruktoru.
 * Za jménem rozliší typovanou vazbu a konstruktor podle dvojtečky. */
static ErrorCode parse_pattern(Parser *parser, AstMatchCase *branch) {
  TokenStream *tokens = &parser->tokens;
  if (tokens->current.kind == TOKEN_WILDCARD) {
    branch->kind = AST_PATTERN_WILDCARD;
    return advance(tokens);
  }
  if (tokens->current.kind != TOKEN_IDENTIFIER) {
    branch->kind = AST_PATTERN_LITERAL;
    return parse_pattern_literal(tokens, &branch->literal);
  }
  ErrorCode error = parser_read_identifier(tokens, &branch->name);
  if (error != ERR_OK)
    return error;
  if (tokens->current.kind == TOKEN_COLON) {
    branch->kind = AST_PATTERN_TYPED;
    error = advance(tokens);
    if (error == ERR_OK)
      error = parser_read_type_tree(parser, &branch->type);
    return error;
  }
  branch->kind = AST_PATTERN_CONSTRUCTOR;
  error = expect(tokens, TOKEN_LPAREN);
  AstParameter **tail = &branch->bindings;
  while (error == ERR_OK && tokens->current.kind != TOKEN_RPAREN) {
    *tail = calloc(1, sizeof(**tail));
    if (*tail == NULL)
      return ERR_INTERNAL;
    error = parser_read_identifier(tokens, &(*tail)->name);
    tail = &(*tail)->next;
    if (error != ERR_OK || tokens->current.kind != TOKEN_COMMA)
      break;
    error = advance(tokens);
    if (error == ERR_OK && tokens->current.kind == TOKEN_RPAREN &&
        !tokens->current.preceded_by_line_break)
      return ERR_SYNTAX;
  }
  if (error == ERR_OK)
    error = expect(tokens, TOKEN_RPAREN);
  return error;
}

/** Připojí výraz match k už přečtené hodnotě. První case určí odsazení
 * všech větví a každý výsledek může obsahovat další složený výraz. */
static ErrorCode parse_match(Parser *parser, AstExpr **out) {
  TokenStream *tokens = &parser->tokens;
  size_t indentation = tokens->current.indentation;
  AstExpr *match = ast_expr_new(AST_EXPR_MATCH);
  if (match == NULL)
    return ERR_INTERNAL;
  match->location = (*out)->location;
  match->as.match.subject = *out;
  *out = match;
  ErrorCode error = advance(tokens);
  if (error == ERR_OK)
    error = expect(tokens, TOKEN_EOL);
  if (error == ERR_OK)
    error = skip_line_endings(tokens);
  if (error != ERR_OK)
    return error;
  if (tokens->current.kind != TOKEN_CASE ||
      tokens->current.indentation <= indentation)
    return ERR_SYNTAX;

  size_t case_indentation = tokens->current.indentation;
  AstMatchCase **tail = &match->as.match.cases;
  for (;;) {
    AstMatchCase *branch = calloc(1, sizeof(*branch));
    if (branch == NULL)
      return ERR_INTERNAL;
    *tail = branch;
    tail = &branch->next;
    branch->location = current_location(tokens);
    error = advance(tokens);
    if (error == ERR_OK)
      error = parse_pattern(parser, branch);
    if (error == ERR_OK && tokens->current.kind == TOKEN_IF) {
      error = advance(tokens);
      if (error == ERR_OK)
        error = parse_expression(parser, &branch->guard);
    }
    if (error == ERR_OK)
      error = expect(tokens, TOKEN_ARROW);
    if (error == ERR_OK)
      error = parse_expression(parser, &branch->result);
    if (error == ERR_OK && tokens->current.kind == TOKEN_EOL)
      error = skip_line_endings(tokens);
    if (error != ERR_OK)
      return error;
    // Konec vstupu nebo zavírací závorka interpolace ukončí celý match.
    const Token *next = &tokens->current;
    if (next->kind == TOKEN_EOF || next->kind == TOKEN_INTERPOLATION_CLOSE)
      return ERR_OK;
    if (!next->starts_logical_line)
      return ERR_SYNTAX;
    // Méně odsazený řádek patří nadřazené konstrukci.
    if (next->indentation < case_indentation)
      return ERR_OK;
    if (next->indentation != case_indentation || next->kind != TOKEN_CASE)
      return ERR_SYNTAX;
  }
}

/** Složí operátory a operandy pomocí precedenční analýzy. Potom může
 * načíst rozsah nebo match. Vnější oddělovač ponechá nadřazené konstrukci. */
static ErrorCode parse_expression(Parser *parser, AstExpr **out) {
  TokenStream *tokens = &parser->tokens;
  AstLocation location = current_location(tokens);
  ErrorCode error = expr_parse_with_primary(tokens, out, parse_primary, parser);
  if (error == ERR_OK) {
    bool inclusive = at_range_word(tokens, "to");
    if (inclusive || at_range_word(tokens, "until"))
      error = parse_range(parser, inclusive, out);
  }
  if (error == ERR_OK && tokens->current.kind == TOKEN_MATCH &&
      !tokens->current.starts_logical_line)
    error = parse_match(parser, out);
  if (error != ERR_OK) {
    ast_expr_free(*out);
    *out = NULL;
    return error;
  }
  (*out)->location = location;
  return ERR_OK;
}

/** Přečte val nebo var s nepovinným typem a povinnou počáteční hodnotou. */
static ErrorCode parse_declaration(Parser *parser, AstStatement *statement) {
  TokenStream *tokens = &parser->tokens;
  size_t indentation = tokens->current.indentation;
  statement->as.declaration.is_mutable = tokens->current.kind == TOKEN_VAR;
  ErrorCode error = advance(tokens);
  if (error != ERR_OK) {
    return error;
  }
  error = parser_read_identifier(tokens, &statement->as.declaration.name);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind == TOKEN_COLON) {
    error = advance(tokens);
    if (error != ERR_OK) {
      return error;
    }
    error = parser_read_type(parser, &statement->as.declaration.declared_type,
                             &statement->as.declaration.type_syntax);
    if (error != ERR_OK) {
      return error;
    }
  }
  error = expect(tokens, TOKEN_EQUAL);
  if (error != ERR_OK) {
    return error;
  }
  // Po znaku = smí na odsazeném řádku začít inicializační lambda.
  bool lambda_continuation = tokens->current.kind == TOKEN_EOL;
  if (lambda_continuation) {
    error = skip_line_endings(tokens);
    if (error != ERR_OK)
      return error;
    if (!tokens->current.starts_logical_line ||
        tokens->current.indentation <= indentation ||
        tokens->current.kind != TOKEN_LPAREN)
      return ERR_SYNTAX;
  }
  AstExpr **initializer = &statement->as.declaration.initializer;
  error = parse_expression(parser, initializer);
  if (error == ERR_OK && lambda_continuation &&
      (*initializer)->kind != AST_EXPR_LAMBDA)
    return ERR_SYNTAX;
  return error;
}

/** jméno = hodnota. Definovanost a měnnost cíle zkontroluje až sémantika. */
static ErrorCode parse_assignment(Parser *parser, AstStatement *statement) {
  TokenStream *tokens = &parser->tokens;
  ErrorCode error =
      parser_read_identifier(tokens, &statement->as.assignment.name);
  if (error != ERR_OK) {
    return error;
  }
  error = expect(tokens, TOKEN_EQUAL);
  if (error != ERR_OK) {
    return error;
  }
  return parse_expression(parser, &statement->as.assignment.value);
}

/** return bez hodnoty poznáme podle konce příkazu. Jeho povolení závisí
 * na návratovém typu funkce, takže patří až do sémantické analýzy. */
static ErrorCode parse_return(Parser *parser, AstStatement *statement) {
  TokenStream *tokens = &parser->tokens;
  ErrorCode error = advance(tokens);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind == TOKEN_EOL ||
      tokens->current.kind == TOKEN_SEMICOLON ||
      tokens->current.kind == TOKEN_ELSE || tokens->current.kind == TOKEN_EOF) {
    return ERR_OK;
  }
  return parse_expression(parser, &statement->as.return_value);
}

static ErrorCode parse_statement(Parser *parser, AstStatement **out);

/** Větev nebo tělo cyklu: odsazený blok či jeden příkaz na stejném řádku. */
static ErrorCode parse_body(Parser *parser, size_t indentation, bool expression,
                            AstBlock *body) {
  TokenStream *tokens = &parser->tokens;
  if (tokens->current.kind == TOKEN_EOL)
    return parser_read_block(parser, indentation, body);
  if (expression)
    return parser_read_expression_body(parser, body);
  AstStatement *statement = NULL;
  ErrorCode error = parse_statement(parser, &statement);
  if (error == ERR_OK) {
    error = ast_block_add_statement(body, statement);
    if (error != ERR_OK)
      ast_statement_free(statement);
  }
  return error;
}

/** else if uchová v AST jako jediný vnořený podmíněný příkaz. */
static ErrorCode parse_else_if(Parser *parser, size_t indentation,
                               bool needs_else, AstBlock *body) {
  TokenStream *tokens = &parser->tokens;
  AstStatement *nested = ast_statement_new(AST_STMT_IF);
  if (nested == NULL)
    return ERR_INTERNAL;
  nested->location = current_location(tokens);
  ErrorCode error = ast_block_add_statement(body, nested);
  if (error != ERR_OK) {
    ast_statement_free(nested);
    return error;
  }
  return parse_conditional(parser, indentation, needs_else,
                           &nested->as.conditional);
}

/** Přečte if jako příkaz nebo jako výraz. Příznak needs_else vyžaduje,
 * aby podmíněný výraz včetně případných else if skončil větví else. */
static ErrorCode parse_conditional(Parser *parser, size_t indentation,
                                   bool needs_else,
                                   AstConditional *conditional) {
  TokenStream *tokens = &parser->tokens;
  ErrorCode error = expect(tokens, TOKEN_IF);
  if (error == ERR_OK)
    error = parse_expression(parser, &conditional->condition);
  if (error == ERR_OK)
    error = expect(tokens, TOKEN_THEN);
  if (error == ERR_OK)
    error =
        parse_body(parser, indentation, needs_else, &conditional->then_branch);
  if (error == ERR_OK)
    error = skip_line_endings(tokens);
  if (error != ERR_OK)
    return error;
  // Méně odsazené else může patřit nadřazené podmínce.
  if (tokens->current.kind != TOKEN_ELSE ||
      tokens->current.indentation != indentation)
    return needs_else ? ERR_SYNTAX : ERR_OK;
  conditional->has_else = true;
  error = advance(tokens);
  if (error != ERR_OK)
    return error;
  if (tokens->current.kind == TOKEN_IF)
    return parse_else_if(parser, indentation, needs_else,
                         &conditional->else_branch);
  return parse_body(parser, indentation, needs_else, &conditional->else_branch);
}

/** while podmínka do EOL blok. Výraz podmínky zde pouze ukládáme do AST. */
static ErrorCode parse_while(Parser *parser, AstStatement *statement) {
  TokenStream *tokens = &parser->tokens;
  size_t indentation = tokens->current.indentation;
  ErrorCode error = advance(tokens);
  if (error != ERR_OK) {
    return error;
  }
  error = parse_expression(parser, &statement->as.loop.condition);
  if (error != ERR_OK) {
    return error;
  }
  error = expect(tokens, TOKEN_DO);
  if (error != ERR_OK) {
    return error;
  }
  return parser_read_block(parser, indentation, &statement->as.loop.body);
}

/** Přečte jeden generátor, případné stráže a tělo cyklu.
 * Na více řádcích jsou stráže zarovnány s generátorem a do s for. */
static ErrorCode parse_for(Parser *parser, AstStatement *statement) {
  TokenStream *tokens = &parser->tokens;
  size_t indentation = tokens->current.indentation;
  ErrorCode error = advance(tokens);
  if (error != ERR_OK)
    return error;
  // O podobě celé hlavičky rozhoduje, zda je hned za for konec řádku.
  bool multiline = tokens->current.kind == TOKEN_EOL;
  if (multiline) {
    error = skip_line_endings(tokens);
    if (error != ERR_OK)
      return error;
    if (!tokens->current.starts_logical_line ||
        tokens->current.indentation <= indentation)
      return ERR_SYNTAX;
  }
  size_t generator_indentation = tokens->current.indentation;
  error = parser_read_identifier(tokens, &statement->as.for_loop.variable);
  if (error == ERR_OK)
    error = expect(tokens, TOKEN_GENERATOR);
  if (error == ERR_OK)
    error = parse_expression(parser, &statement->as.for_loop.source);
  AstExprArgument **guard_slot = &statement->as.for_loop.guards;
  if (error == ERR_OK && multiline)
    error = finish_logical_line(tokens);
  while (error == ERR_OK && tokens->current.kind == TOKEN_IF) {
    if (tokens->current.starts_logical_line != multiline ||
        tokens->current.indentation != generator_indentation)
      return ERR_SYNTAX;
    AstExprArgument *guard = calloc(1, sizeof(*guard));
    if (guard == NULL)
      return ERR_INTERNAL;
    // Cyklus drží místo pro další stráž. Připojený uzel už vlastní AST.
    *guard_slot = guard;
    guard_slot = &guard->next;
    error = advance(tokens); // Spotřebuje ověřené if.
    if (error == ERR_OK)
      error = parse_expression(parser, &guard->expression);
    if (error == ERR_OK && multiline)
      error = finish_logical_line(tokens);
  }
  if (error != ERR_OK)
    return error;
  if (tokens->current.starts_logical_line != multiline ||
      tokens->current.indentation != indentation)
    return ERR_SYNTAX;
  error = expect(tokens, TOKEN_DO);
  if (error == ERR_OK)
    error =
        parse_body(parser, indentation, false, &statement->as.for_loop.body);
  return error;
}

/** První token vybírá pravidlo. U identifikátoru peek odliší přiřazení
 * od volání či výrazu, aniž bychom identifikátor předčasně spotřebovali. */
static ErrorCode parse_statement(Parser *parser, AstStatement **out) {
  TokenStream *tokens = &parser->tokens;
  AstStatementKind kind;
  switch (tokens->current.kind) {
  case TOKEN_VAL:
  case TOKEN_VAR:
    kind = AST_STMT_DECLARATION;
    break;
  case TOKEN_RETURN:
    kind = AST_STMT_RETURN;
    break;
  case TOKEN_IF:
    kind = AST_STMT_IF;
    break;
  case TOKEN_WHILE:
    kind = AST_STMT_WHILE;
    break;
  case TOKEN_FOR:
    kind = AST_STMT_FOR;
    break;
  case TOKEN_IDENTIFIER: {
    TokenKind following;
    ErrorCode error = token_stream_peek(tokens, &following);
    if (error != ERR_OK) {
      return error;
    }
    if (following == TOKEN_EQUAL) {
      kind = AST_STMT_ASSIGNMENT;
    } else {
      kind = AST_STMT_EXPRESSION;
    }
    break;
  }
  default:
    // Specifikace nedovoluje začít logický řádek operátorem.
    if (tokens->current.starts_logical_line &&
        (tokens->current.kind == TOKEN_MINUS ||
         tokens->current.kind == TOKEN_PLUS ||
         tokens->current.kind == TOKEN_NOT)) {
      return ERR_SYNTAX;
    }
    kind = AST_STMT_EXPRESSION;
  }

  AstStatement *statement = ast_statement_new(kind);
  if (statement == NULL) {
    return ERR_INTERNAL;
  }
  statement->location = current_location(tokens);
  ErrorCode error;
  switch (kind) {
  case AST_STMT_DECLARATION:
    error = parse_declaration(parser, statement);
    break;
  case AST_STMT_ASSIGNMENT:
    error = parse_assignment(parser, statement);
    break;
  case AST_STMT_RETURN:
    error = parse_return(parser, statement);
    break;
  case AST_STMT_IF:
    error = parse_conditional(parser, tokens->current.indentation, false,
                              &statement->as.conditional);
    break;
  case AST_STMT_WHILE:
    error = parse_while(parser, statement);
    break;
  case AST_STMT_FOR:
    error = parse_for(parser, statement);
    break;
  case AST_STMT_EXPRESSION:
    error = parse_expression(parser, &statement->as.expression);
    break;
  default:
    error = ERR_INTERNAL;
    break;
  }
  if (error != ERR_OK) {
    ast_statement_free(statement);
    return error;
  }
  *out = statement;
  return ERR_OK;
}

/** Jeden logický řádek může obsahovat více příkazů oddělených středníkem.
 * Příkaz s vnořeným blokem může už ponechat první token dalšího řádku. */
static ErrorCode parse_statement_line(Parser *parser, AstBlock *block) {
  TokenStream *tokens = &parser->tokens;
  for (;;) {
    AstStatement *statement = NULL;
    ErrorCode error = parse_statement(parser, &statement);
    if (error != ERR_OK) {
      return error;
    }
    error = ast_block_add_statement(block, statement);
    if (error != ERR_OK) {
      ast_statement_free(statement);
      return error;
    }
    if (tokens->current.starts_logical_line ||
        tokens->current.kind == TOKEN_INTERPOLATION_CLOSE) {
      return ERR_OK;
    }

    if (tokens->current.kind == TOKEN_SEMICOLON) {
      error = advance(tokens);
      if (error != ERR_OK) {
        return error;
      }
      if (tokens->current.kind != TOKEN_EOL &&
          tokens->current.kind != TOKEN_EOF) {
        continue; // Další příkaz na témže logickém řádku.
      }
    }
    if (tokens->current.kind != TOKEN_EOL &&
        tokens->current.kind != TOKEN_EOF) {
      return ERR_SYNTAX;
    }
    return skip_line_endings(tokens);
  }
}

/** Za hlavičkou musí být EOL a neprázdný více odsazený blok. První příkaz
 * určí úroveň bloku. Menší odsazení jej ukončí, token patří nadřazené úrovni.
 * Chyby struktury bloků vracíme jako 2; lexikální chyby předává scanner. */
ErrorCode parser_read_block(Parser *parser, size_t parent_indentation,
                            AstBlock *block) {
  TokenStream *tokens = &parser->tokens;
  ErrorCode error = expect(tokens, TOKEN_EOL);
  if (error != ERR_OK) {
    return error;
  }
  error = skip_line_endings(tokens);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind == TOKEN_EOF ||
      tokens->current.kind == TOKEN_INTERPOLATION_CLOSE ||
      !tokens->current.starts_logical_line ||
      tokens->current.indentation <= parent_indentation) {
    return ERR_SYNTAX;
  }
  block->indentation = tokens->current.indentation;

  while (tokens->current.kind != TOKEN_EOF &&
         tokens->current.kind != TOKEN_INTERPOLATION_CLOSE) {
    if (tokens->current.indentation < block->indentation) {
      break; // Token neodebíráme: může to být například else nadřazeného if.
    }
    if (tokens->current.indentation != block->indentation ||
        !tokens->current.starts_logical_line) {
      return ERR_SYNTAX;
    }
    error = parse_statement_line(parser, block);
    if (error != ERR_OK) {
      return error;
    }
  }
  return ERR_OK;
}
