/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser.c
 * Popis: Rekurzivní sestup pro základní IFJ26, výrazy zpracovává expr.c.
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "parser.h"
#include "expr.h"

#include <stdlib.h>
#include <string.h>

/* Všechny funkce pracují nad stejným proudem. current je token, který právě
 * rozhodujeme. advance jej spotřebuje, peek pouze zjistí následující druh.
 * Čtení příkazů vytváří AST, žádný vstupní příkaz se zde nevykonává. */

/** Spotřebuje current a načte následující token, případně předá chybu zdroje.
 */
static ErrorCode advance(TokenStream *tokens) {
  return token_stream_advance(tokens);
}

/** Očekává konkrétní druh tokenu. Pokud souhlasí, spotřebuje jej. */
static ErrorCode expect(TokenStream *tokens, TokenKind kind) {
  if (tokens->current.kind != kind) {
    return ERR_SYNTAX;
  }
  return advance(tokens);
}

/** Přeskočí EOL, nikoli odsazení dalšího neprázdného řádku. */
static ErrorCode skip_line_endings(TokenStream *tokens) {
  while (tokens->current.kind == TOKEN_EOL) {
    ErrorCode error = advance(tokens);
    if (error != ERR_OK) {
      return error;
    }
  }
  return ERR_OK;
}

/** Pozici zkopírujeme dříve, než advance nahradí current dalším tokenem. */
static AstLocation current_location(const TokenStream *tokens) {
  return (AstLocation){tokens->current.line, tokens->current.column};
}

/** Zkopíruje identifikátor pro AST a pak jej spotřebuje. I při chybě advance
 * už kopie patří volajícímu uzlu, který ji při úklidu uvolní. */
static ErrorCode parse_identifier(TokenStream *tokens, char **out) {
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

/** Typové anotace základního jazyka: Int, Double, String a Unit. */
static ErrorCode parse_type(TokenStream *tokens, AstType *out) {
  switch (tokens->current.kind) {
  case TOKEN_INT:
    *out = AST_TYPE_INT;
    break;
  case TOKEN_DOUBLE:
    *out = AST_TYPE_DOUBLE;
    break;
  case TOKEN_STRING:
    *out = AST_TYPE_STRING;
    break;
  case TOKEN_UNIT:
    *out = AST_TYPE_UNIT;
    break;
  // AI (Codex): Neznámé jméno typu má vlastní návratový kód.
  case TOKEN_IDENTIFIER:  // AI (Codex), prompt: "Vrat 3 pro neznamy typ."
    return ERR_UNDEFINED; // AI (Codex)
  default:
    return ERR_SYNTAX;
  }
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

/** Parametry mají tvar (jméno: typ, ...). Nový parametr hned připojíme
 * k hlavičce, aby jej při libovolné další chybě uklidila společně s funkcí. */
static ErrorCode parse_parameters(TokenStream *tokens,
                                  AstFunctionHeader *header) {
  ErrorCode error = expect(tokens, TOKEN_LPAREN);
  if (error != ERR_OK) {
    return error;
  }
  AstParameter *last = NULL;
  while (tokens->current.kind != TOKEN_RPAREN) {
    AstParameter *parameter = calloc(1, sizeof(*parameter));
    if (parameter == NULL) {
      return ERR_INTERNAL;
    }
    if (last == NULL) {
      header->parameters = parameter;
    } else {
      last->next = parameter;
    }
    last = parameter;

    error = parse_identifier(tokens, &parameter->name);
    if (error != ERR_OK) {
      return error;
    }
    error = expect(tokens, TOKEN_COLON);
    if (error != ERR_OK) {
      return error;
    }
    error = parse_type(tokens, &parameter->type);
    if (error != ERR_OK) {
      return error;
    }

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

/** Přečte [@main] def jméno(parametry) [: typ] = . Po návratu current
 * obsahuje první token těla, nebo EOL otevírající odsazený blok. */
static ErrorCode parse_function_header(TokenStream *tokens,
                                       AstFunctionHeader *header) {
  ErrorCode error;
  if (tokens->current.kind == TOKEN_MAIN) {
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
  if (tokens->current.indentation != 0) {
    return ERR_SYNTAX;
  }
  error = expect(tokens, TOKEN_DEF);
  if (error != ERR_OK) {
    return error;
  }
  error = parse_identifier(tokens, &header->name);
  if (error != ERR_OK) {
    return error;
  }
  error = parse_parameters(tokens, header);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind == TOKEN_COLON) {
    error = advance(tokens);
    if (error != ERR_OK) {
      return error;
    }
    error = parse_type(tokens, &header->return_type);
    if (error != ERR_OK) {
      return error;
    }
  }
  return expect(tokens, TOKEN_EQUAL);
}

/** Zde jen poznáme možný začátek. Priority a závorky patří do expr.c. */
static bool starts_expression(TokenKind kind) {
  return kind == TOKEN_IDENTIFIER || kind == TOKEN_INTEGER_LITERAL ||
         kind == TOKEN_DOUBLE_LITERAL || kind == TOKEN_STRING_LITERAL ||
         kind == TOKEN_LPAREN || kind == TOKEN_MINUS;
}

/** Expr převezme stejný proud a vrátí podstrom. Vnější oddělovač musí
 * ponechat v current (např. EOL, středník, then nebo do). */
static ErrorCode parse_expression(TokenStream *tokens, AstExpr **out) {
  if (!starts_expression(tokens->current.kind)) {
    return ERR_SYNTAX;
  }
  AstLocation location = current_location(tokens);
  ErrorCode error = expr_parse(tokens, out);
  if (error == ERR_OK && tokens->error != ERR_OK) {
    error = tokens->error;
  }
  if (error == ERR_OK && *out == NULL) {
    error = ERR_INTERNAL;
  }
  if (error != ERR_OK) {
    ast_expr_free(*out);
    *out = NULL;
    return error;
  }
  (*out)->location = location;
  return ERR_OK;
}

/** Argument základního volání je term: číslo, řetězec, proměnná nebo ().
 * U záporného čísla dovolíme '-' a číselný literál, ale nikoli obecný výraz. */
static ErrorCode parse_argument(TokenStream *tokens, AstExpr **out) {
  AstLocation location = current_location(tokens);
  bool negative = tokens->current.kind == TOKEN_MINUS;
  ErrorCode error;
  if (negative) {
    error = advance(tokens);
    if (error != ERR_OK) {
      return error;
    }
    if (tokens->current.kind != TOKEN_INTEGER_LITERAL &&
        tokens->current.kind != TOKEN_DOUBLE_LITERAL) {
      return ERR_SYNTAX;
    }
  }
  switch (tokens->current.kind) {
  case TOKEN_INTEGER_LITERAL:
    *out = ast_expr_integer(tokens->current.value.integer);
    break;
  case TOKEN_DOUBLE_LITERAL:
    *out = ast_expr_double(tokens->current.value.decimal);
    break;
  case TOKEN_STRING_LITERAL:
    if (tokens->current.text == NULL) {
      return ERR_INTERNAL;
    }
    *out = ast_expr_string(tokens->current.text);
    break;
  case TOKEN_IDENTIFIER:
    if (tokens->current.text == NULL) {
      return ERR_INTERNAL;
    }
    *out = ast_expr_identifier(tokens->current.text);
    break;
  case TOKEN_LPAREN:
    error = advance(tokens);
    if (error != ERR_OK) {
      return error;
    }
    if (tokens->current.kind != TOKEN_RPAREN) {
      return ERR_SYNTAX;
    }
    *out = ast_expr_unit();
    break;
  default:
    return ERR_SYNTAX;
  }
  if (*out == NULL) {
    return ERR_INTERNAL;
  }
  (*out)->location = location;
  if (negative) {
    AstExpr *unary = ast_expr_unary(AST_OP_NEGATE, *out);
    if (unary == NULL) {
      ast_expr_free(*out);
      *out = NULL;
      return ERR_INTERNAL;
    }
    unary->location = location;
    *out = unary;
  }
  error = advance(tokens);
  if (error != ERR_OK) {
    ast_expr_free(*out);
    *out = NULL;
  }
  return error;
}

/** Přečte celé volání jméno(argumenty). Jméno zkopíruje konstruktor AST
 * ještě před advance. Při chybě se uvolní volání i již připojené argumenty. */
static ErrorCode parse_call(TokenStream *tokens, AstExpr **out) {
  if (tokens->current.text == NULL) {
    return ERR_INTERNAL;
  }
  AstExpr *call = ast_expr_call(tokens->current.text);
  if (call == NULL) {
    return ERR_INTERNAL;
  }
  call->location = current_location(tokens);
  ErrorCode error = advance(tokens);
  if (error == ERR_OK) {
    error = expect(tokens, TOKEN_LPAREN);
  }

  while (error == ERR_OK && tokens->current.kind != TOKEN_RPAREN) {
    AstExpr *argument = NULL;
    error = parse_argument(tokens, &argument);
    if (error != ERR_OK) {
      break;
    }
    error = ast_expr_call_add_argument(call, argument);
    if (error != ERR_OK) {
      ast_expr_free(argument);
      break;
    }
    if (tokens->current.kind != TOKEN_COMMA) {
      break;
    }
    error = advance(tokens);
    if (error == ERR_OK && tokens->current.kind == TOKEN_RPAREN &&
        !tokens->current.preceded_by_line_break) {
      error = ERR_SYNTAX;
    }
  }
  if (error == ERR_OK) {
    error = expect(tokens, TOKEN_RPAREN);
  }
  if (error != ERR_OK) {
    ast_expr_free(call);
    return error;
  }
  *out = call;
  return ERR_OK;
}

/** Inicializace, pravá strana i return dovolují buď celý výraz, nebo celé
 * volání. peek ponechá identifikátor v current i pro následné expr_parse. */
static ErrorCode parse_value(TokenStream *tokens, AstExpr **out) {
  if (tokens->current.kind == TOKEN_IDENTIFIER) {
    TokenKind following;
    ErrorCode error = token_stream_peek(tokens, &following);
    if (error != ERR_OK) {
      return error;
    }
    if (following == TOKEN_LPAREN) {
      return parse_call(tokens, out);
    }
  }
  return parse_expression(tokens, out);
}

// Blok obsahuje příkazy a if/while zase obsahují blok. Proto dopředná
// deklarace.
static ErrorCode parse_block(TokenStream *tokens, size_t parent_indentation,
                             AstBlock *block);

/** val/var jméno [: typ] = hodnota. Uzel vlastní všechny uložené údaje. */
static ErrorCode parse_declaration(TokenStream *tokens,
                                   AstStatement *statement) {
  statement->as.declaration.is_mutable = tokens->current.kind == TOKEN_VAR;
  ErrorCode error = advance(tokens);
  if (error != ERR_OK) {
    return error;
  }
  error = parse_identifier(tokens, &statement->as.declaration.name);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind == TOKEN_COLON) {
    error = advance(tokens);
    if (error != ERR_OK) {
      return error;
    }
    error = parse_type(tokens, &statement->as.declaration.declared_type);
    if (error != ERR_OK) {
      return error;
    }
  }
  error = expect(tokens, TOKEN_EQUAL);
  if (error != ERR_OK) {
    return error;
  }
  return parse_value(tokens, &statement->as.declaration.initializer);
}

/** jméno = hodnota. Definovanost a měnnost cíle zkontroluje až sémantika. */
static ErrorCode parse_assignment(TokenStream *tokens,
                                  AstStatement *statement) {
  ErrorCode error = parse_identifier(tokens, &statement->as.assignment.name);
  if (error != ERR_OK) {
    return error;
  }
  error = expect(tokens, TOKEN_EQUAL);
  if (error != ERR_OK) {
    return error;
  }
  return parse_value(tokens, &statement->as.assignment.value);
}

/** return bez hodnoty poznáme podle konce příkazu. Jeho povolení závisí
 * na návratovém typu funkce, takže patří až do sémantické analýzy. */
static ErrorCode parse_return(TokenStream *tokens, AstStatement *statement) {
  ErrorCode error = advance(tokens);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind == TOKEN_EOL ||
      tokens->current.kind == TOKEN_SEMICOLON ||
      tokens->current.kind == TOKEN_EOF) {
    return ERR_OK;
  }
  return parse_value(tokens, &statement->as.return_value);
}

/** if podmínka then EOL blok else EOL blok. else je v základu povinné
 * a musí ležet na samostatném řádku na stejné úrovni jako toto if. */
static ErrorCode parse_if(TokenStream *tokens, AstStatement *statement) {
  size_t indentation = tokens->current.indentation;
  ErrorCode error = advance(tokens);
  if (error != ERR_OK) {
    return error;
  }
  error = parse_expression(tokens, &statement->as.conditional.condition);
  if (error != ERR_OK) {
    return error;
  }
  error = expect(tokens, TOKEN_THEN);
  if (error != ERR_OK) {
    return error;
  }
  error =
      parse_block(tokens, indentation, &statement->as.conditional.then_branch);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind != TOKEN_ELSE ||
      !tokens->current.starts_logical_line ||
      tokens->current.indentation != indentation) {
    return ERR_SYNTAX;
  }
  error = advance(tokens);
  if (error != ERR_OK) {
    return error;
  }
  return parse_block(tokens, indentation,
                     &statement->as.conditional.else_branch);
}

/** while podmínka do EOL blok. Výraz podmínky zde pouze ukládáme do AST. */
static ErrorCode parse_while(TokenStream *tokens, AstStatement *statement) {
  size_t indentation = tokens->current.indentation;
  ErrorCode error = advance(tokens);
  if (error != ERR_OK) {
    return error;
  }
  error = parse_expression(tokens, &statement->as.loop.condition);
  if (error != ERR_OK) {
    return error;
  }
  error = expect(tokens, TOKEN_DO);
  if (error != ERR_OK) {
    return error;
  }
  return parse_block(tokens, indentation, &statement->as.loop.body);
}

/** První token vybírá pravidlo. U identifikátoru peek odliší přiřazení
 * od volání či výrazu, aniž bychom identifikátor předčasně spotřebovali. */
static ErrorCode parse_statement(TokenStream *tokens, AstStatement **out) {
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
    if (!starts_expression(tokens->current.kind)) {
      return ERR_SYNTAX;
    }
    // Specifikace nedovoluje začít logický řádek operátorem.
    if (tokens->current.starts_logical_line &&
        tokens->current.kind == TOKEN_MINUS) {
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
    error = parse_declaration(tokens, statement);
    break;
  case AST_STMT_ASSIGNMENT:
    error = parse_assignment(tokens, statement);
    break;
  case AST_STMT_RETURN:
    error = parse_return(tokens, statement);
    break;
  case AST_STMT_IF:
    error = parse_if(tokens, statement);
    break;
  case AST_STMT_WHILE:
    error = parse_while(tokens, statement);
    break;
  case AST_STMT_EXPRESSION:
    error = parse_value(tokens, &statement->as.expression);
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
 * if/while spotřebují konce řádků při čtení svých bloků, prostý příkaz nikoli.
 */
static ErrorCode parse_statement_line(TokenStream *tokens, AstBlock *block) {
  for (;;) {
    AstStatement *statement = NULL;
    ErrorCode error = parse_statement(tokens, &statement);
    if (error != ERR_OK) {
      return error;
    }
    error = ast_block_add_statement(block, statement);
    if (error != ERR_OK) {
      ast_statement_free(statement);
      return error;
    }
    if (statement->kind == AST_STMT_IF || statement->kind == AST_STMT_WHILE) {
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
static ErrorCode parse_block(TokenStream *tokens, size_t parent_indentation,
                             AstBlock *block) {
  ErrorCode error = expect(tokens, TOKEN_EOL);
  if (error != ERR_OK) {
    return error;
  }
  error = skip_line_endings(tokens);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind == TOKEN_EOF ||
      !tokens->current.starts_logical_line ||
      tokens->current.indentation <= parent_indentation) {
    return ERR_SYNTAX;
  }
  block->indentation = tokens->current.indentation;

  while (tokens->current.kind != TOKEN_EOF) {
    if (tokens->current.indentation < block->indentation) {
      break; // Token neodebíráme: může to být například else nadřazeného if.
    }
    if (tokens->current.indentation != block->indentation ||
        !tokens->current.starts_logical_line) {
      return ERR_SYNTAX;
    }
    error = parse_statement_line(tokens, block);
    if (error != ERR_OK) {
      return error;
    }
  }
  return ERR_OK;
}

/** Funkce má buď odsazený blok, nebo jediný výraz/volání za '='.
 * Jednořádkové tělo uložíme jako blok s jedním výrazovým příkazem, aby další
 * moduly mohly obě podoby zpracovat stejným způsobem. */
static ErrorCode parse_function(TokenStream *tokens, AstFunction *function) {
  function->location = current_location(tokens);
  ErrorCode error = parse_function_header(tokens, &function->header);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind == TOKEN_EOL) {
    return parse_block(tokens, 0, &function->body);
  }

  function->single_line_body = true;
  AstStatement *statement = ast_statement_new(AST_STMT_EXPRESSION);
  if (statement == NULL) {
    return ERR_INTERNAL;
  }
  statement->location = current_location(tokens);
  error = ast_block_add_statement(&function->body, statement);
  if (error != ERR_OK) {
    ast_statement_free(statement);
    return error;
  }
  // Od připojení už příkaz vlastní funkce a uklidí jej i při následující chybě.
  error = parse_value(tokens, &statement->as.expression);
  if (error != ERR_OK) {
    return error;
  }
  if (tokens->current.kind != TOKEN_EOL && tokens->current.kind != TOKEN_EOF) {
    return ERR_SYNTAX;
  }
  return skip_line_endings(tokens);
}

/** Program tvoří prolog a potom jen definice funkcí na nulové úrovni. */
static ErrorCode parse_program(TokenStream *tokens, AstProgram *program) {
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
      return ERR_SYNTAX;
    }
    AstFunction *function = ast_function_new();
    if (function == NULL) {
      return ERR_INTERNAL;
    }
    error = parse_function(tokens, function);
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

/** Jediný veřejný vstup parseru. Rozpracovaný strom držíme lokálně: při chybě
 * jej celý uklidíme, při úspěchu přejde do out a vlastní jej volající. */
ErrorCode parser_parse(TokenSource next, void *context, AstProgram *out) {
  if (next == NULL || out == NULL || out->functions != NULL ||
      out->last_function != NULL || out->function_count != 0) {
    return ERR_INTERNAL;
  }
  TokenStream tokens;
  AstProgram program = {0};
  ErrorCode error = token_stream_init(&tokens, next, context);
  if (error == ERR_OK) {
    error = parse_program(&tokens, &program);
  }
  token_stream_destroy(&tokens);
  if (error != ERR_OK) {
    ast_program_free(&program);
    return error;
  }
  *out = program;
  return ERR_OK;
}
