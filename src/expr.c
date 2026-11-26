/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: expr.c
 * Popis: Precedenční syntaktická analýza výrazů.
 * Autoři: Terézia Mizeráková (xmizert00), Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "expr.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/** Nastaví zásobník do prázdného stavu. Paměť přidělí až první vložení. */
void expr_stack_init(ExprStack *stack) {
  if (stack != NULL)
    *stack = (ExprStack){0};
}

/** Přidá položku na vrchol. Při chybě alokace ji dál vlastní volající. */
ErrorCode expr_stack_push(ExprStack *stack, ExprStackItem item) {
  if (stack == NULL)
    return ERR_INTERNAL;
  if (stack->count == stack->capacity) {
    size_t limit = SIZE_MAX / sizeof(*stack->items);
    if (stack->capacity >= limit)
      return ERR_INTERNAL;
    size_t capacity = stack->capacity == 0 ? 16 : stack->capacity;
    if (capacity > limit / 2)
      capacity = limit;
    else if (stack->capacity != 0)
      capacity *= 2;
    ExprStackItem *items = realloc(stack->items, capacity * sizeof(*items));
    if (items == NULL)
      return ERR_INTERNAL;
    stack->items = items;
    stack->capacity = capacity;
  }
  stack->items[stack->count++] = item;
  return ERR_OK;
}

/** Vrátí vypůjčený ukazatel na vrchol bez odebrání položky. */
const ExprStackItem *expr_stack_top(const ExprStack *stack) {
  return stack == NULL || stack->count == 0 ? NULL
                                            : &stack->items[stack->count - 1];
}

/** Odebere položku z vrcholu a předá její podstrom volajícímu. */
ErrorCode expr_stack_pop(ExprStack *stack, ExprStackItem *out) {
  if (stack == NULL || out == NULL || stack->count == 0)
    return ERR_INTERNAL;
  *out = stack->items[--stack->count];
  return ERR_OK;
}

/** Uvolní podstromy, které při ukončení analýzy zůstaly na zásobníku. */
void expr_stack_destroy(ExprStack *stack) {
  if (stack == NULL)
    return;
  for (size_t i = 0; i < stack->count; ++i)
    ast_expr_free(stack->items[i].expression);
  free(stack->items);
  *stack = (ExprStack){0};
}

/** Vytvoří uzel z literálu nebo jména. Text zkopíruje před dalším čtením. */
static ErrorCode operand_from_token(const Token *token, AstExpr **out) {
  switch (token->kind) {
  case TOKEN_INTEGER_LITERAL:
    *out = ast_expr_integer(token->value.integer);
    break;
  case TOKEN_DOUBLE_LITERAL:
    *out = ast_expr_double(token->value.decimal);
    break;
  case TOKEN_BOOLEAN_LITERAL:
    *out = ast_expr_boolean(token->value.boolean);
    break;
  case TOKEN_STRING_LITERAL:
    *out = ast_expr_string(token->text);
    break;
  case TOKEN_IDENTIFIER:
    *out = ast_expr_identifier(token->text);
    break;
  default:
    return ERR_OK; // Operátory a závorky vlastní podstrom nemají.
  }
  return *out != NULL ? ERR_OK : ERR_INTERNAL;
}

/** Přesune aktuální terminál na zásobník a načte následující token. */
ErrorCode expr_shift(TokenStream *stream, ExprStack *stack) {
  if (stream == NULL || stack == NULL || !stream->started ||
      stream->next == NULL)
    return ERR_INTERNAL;
  if (stream->error != ERR_OK)
    return stream->error;
  if (stream->current.kind == TOKEN_EOF)
    return ERR_SYNTAX;
  ExprStackItem item = {.kind = EXPR_ITEM_TERMINAL,
                        .terminal = stream->current.kind};
  ErrorCode error = operand_from_token(&stream->current, &item.expression);
  if (error != ERR_OK)
    return error;
  error = expr_stack_push(stack, item);
  if (error != ERR_OK) {
    ast_expr_free(item.expression);
    return error;
  }
  return token_stream_advance(stream);
}

// AI generated (Codex)
typedef enum {
  PREC_OR,
  PREC_AND,
  PREC_EQUALITY,
  PREC_RELATIONAL,
  PREC_ADDITIVE,
  PREC_MULTIPLICATIVE,
  PREC_UNARY,
  PREC_OPEN,
  PREC_CLOSE,
  PREC_OPERAND,
  PREC_END,
  PREC_COUNT,
} PrecedenceSymbol;

// AI generated (Codex)
/* Vztahy z tabulky: '<' posun se značkou, '=' posun bez značky,
 * '>' redukce, '-' chyba a 'A' přijetí. Řádek patří zásobníku. */
static const char precedence_table[PREC_COUNT][PREC_COUNT] = {
    /*                  OR  AND ==  <   +   *   U   (   )   i   $  */
    [PREC_OR] = {'>', '<', '<', '<', '<', '<', '<', '<', '>', '<', '>'},
    [PREC_AND] = {'>', '>', '<', '<', '<', '<', '<', '<', '>', '<', '>'},
    [PREC_EQUALITY] = {'>', '>', '-', '-', '<', '<', '<', '<', '>', '<', '>'},
    [PREC_RELATIONAL] = {'>', '>', '-', '-', '<', '<', '<', '<', '>', '<', '>'},
    [PREC_ADDITIVE] = {'>', '>', '>', '>', '>', '<', '<', '<', '>', '<', '>'},
    [PREC_MULTIPLICATIVE] = {'>', '>', '>', '>', '>', '>', '<', '<', '>', '<',
                             '>'},
    [PREC_UNARY] = {'>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'},
    [PREC_OPEN] = {'<', '<', '<', '<', '<', '<', '<', '<', '=', '<', '-'},
    [PREC_CLOSE] = {'>', '>', '>', '>', '>', '>', '-', '-', '>', '-', '>'},
    [PREC_OPERAND] = {'>', '>', '>', '>', '>', '>', '-', '-', '>', '-', '>'},
    [PREC_END] = {'<', '<', '<', '<', '<', '<', '<', '<', '-', '<', 'A'},
};

/** Přiřadí binární operátor do skupiny. Ostatní tokeny skupinu nemají. */
static PrecedenceSymbol binary_symbol(TokenKind kind) {
  switch (kind) {
  case TOKEN_OR:
    return PREC_OR;
  case TOKEN_AND:
    return PREC_AND;
  case TOKEN_EQUAL_EQUAL:
  case TOKEN_NOT_EQUAL:
    return PREC_EQUALITY;
  case TOKEN_LESS:
  case TOKEN_LESS_EQUAL:
  case TOKEN_GREATER:
  case TOKEN_GREATER_EQUAL:
    return PREC_RELATIONAL;
  case TOKEN_PLUS:
  case TOKEN_MINUS:
  case TOKEN_CONCAT:
    return PREC_ADDITIVE;
  case TOKEN_STAR:
  case TOKEN_SLASH:
    return PREC_MULTIPLICATIVE;
  default:
    return PREC_END;
  }
}
/** Převede rozpoznaný operátor na druh uzlu. Minus má dva významy. */
AstOperator ast_operator(TokenKind kind, bool unary) {
  switch (kind) {
  case TOKEN_MINUS:
    return unary ? AST_OP_NEGATE : AST_OP_SUBTRACT;
  case TOKEN_NOT:
    return AST_OP_NOT;
  case TOKEN_PLUS:
    return AST_OP_ADD;
  case TOKEN_CONCAT: // AI (Codex), prompt k rozšířením. Operátor v AST.
    return AST_OP_CONCAT;
  case TOKEN_STAR:
    return AST_OP_MULTIPLY;
  case TOKEN_SLASH:
    return AST_OP_DIVIDE;
  case TOKEN_LESS:
    return AST_OP_LESS;
  case TOKEN_LESS_EQUAL:
    return AST_OP_LESS_EQUAL;
  case TOKEN_GREATER:
    return AST_OP_GREATER;
  case TOKEN_GREATER_EQUAL:
    return AST_OP_GREATER_EQUAL;
  case TOKEN_EQUAL_EQUAL:
    return AST_OP_EQUAL;
  case TOKEN_NOT_EQUAL:
    return AST_OP_NOT_EQUAL;
  case TOKEN_AND:
    return AST_OP_AND;
  default:
    return AST_OP_OR;
  }
}

/** Určí, zda může token stát před operandem jako unární operátor. */
bool is_unary_operator(TokenKind kind) {
  return kind == TOKEN_PLUS || kind == TOKEN_MINUS || kind == TOKEN_NOT;
}
/** Rozpozná literál nebo jméno, které tvoří operand z jediného tokenu. */
bool is_operand_token(TokenKind kind) {
  return kind == TOKEN_INTEGER_LITERAL || kind == TOKEN_DOUBLE_LITERAL ||
         kind == TOKEN_STRING_LITERAL || kind == TOKEN_BOOLEAN_LITERAL ||
         kind == TOKEN_IDENTIFIER;
}

/** Přečte jednoduchý operand a zapíše do něj pozici původního tokenu.
 * AI (Codex)*/
ErrorCode expr_parse_term(TokenStream *stream, AstExpr **out) {
  if (!is_operand_token(stream->current.kind))
    return ERR_SYNTAX;
  ErrorCode error = operand_from_token(&stream->current, out);
  if (error != ERR_OK)
    return error;
  (*out)->location =
      (AstLocation){stream->current.line, stream->current.column};
  error = token_stream_advance(stream);
  if (error != ERR_OK) {
    ast_expr_free(*out);
    *out = NULL;
  }
  return error;
}

/* AI generated (Codex)*/

/** Rozpozná konkrétní terminál i v zásobníku s neterminály a značkami. */
static bool is_terminal(const ExprStackItem *item, TokenKind kind) {
  return item->kind == EXPR_ITEM_TERMINAL && item->terminal == kind;
}

/** Najde nejvyšší terminál. Zarážka na dně je také terminál. */
static size_t top_terminal(const ExprStack *stack) {
  size_t index = stack->count - 1;
  while (stack->items[index].kind != EXPR_ITEM_TERMINAL)
    --index;
  return index;
}

/** Vloží značku těsně za terminál, případný výraz E zůstane nad ní. */
static ErrorCode mark_handle(ExprStack *stack, size_t position) {
  ExprStackItem marker = {.kind = EXPR_ITEM_HANDLE};
  ErrorCode error = expr_stack_push(stack, marker);
  if (error != ERR_OK)
    return error;
  memmove(&stack->items[position + 1], &stack->items[position],
          (stack->count - position - 1) * sizeof(*stack->items));
  stack->items[position] = marker;
  return ERR_OK;
}

/** Zredukuje položky nad poslední značkou na jeden výraz E. */
ErrorCode expr_reduce(ExprStack *stack) {
  if (stack == NULL)
    return ERR_INTERNAL;

  size_t first = stack->count;
  while (first > 0 && stack->items[first - 1].kind != EXPR_ITEM_HANDLE)
    --first;
  size_t position;
  if (first > 0) {
    position = first - 1;
  } else {
    // Přímé volání expr_reduce bez značky vybírá pravidlo podle vrcholu.
    if (stack->count < 2)
      return ERR_SYNTAX;
    first = stack->count - 2;
    const ExprStackItem *items = stack->items;
    if (first > 0 && ((is_terminal(&items[first + 1], TOKEN_RPAREN) &&
                       items[first].kind == EXPR_ITEM_NONTERMINAL) ||
                      (items[first + 1].kind == EXPR_ITEM_NONTERMINAL &&
                       items[first - 1].kind == EXPR_ITEM_NONTERMINAL)))
      --first;
    position = first;
  }

  size_t length = stack->count - first;
  const ExprStackItem *items = &stack->items[first];
  AstExpr *result;
  if (length == 1 && items[0].kind == EXPR_ITEM_TERMINAL &&
      is_operand_token(items[0].terminal)) {
    result = items[0].expression;
  } else if (length == 2 && is_terminal(&items[0], TOKEN_LPAREN) &&
             is_terminal(&items[1], TOKEN_RPAREN)) {
    result = ast_expr_unit();
  } else if (length == 3 && is_terminal(&items[0], TOKEN_LPAREN) &&
             items[1].kind == EXPR_ITEM_NONTERMINAL &&
             is_terminal(&items[2], TOKEN_RPAREN)) {
    result = items[1].expression;
  } else if (length == 2 && items[0].kind == EXPR_ITEM_TERMINAL &&
             is_unary_operator(items[0].terminal) &&
             items[1].kind == EXPR_ITEM_NONTERMINAL) {
    TokenKind op = items[0].terminal;
    // Unární plus nevytváří nový uzel.
    result = op == TOKEN_PLUS
                 ? items[1].expression
                 : ast_expr_unary(ast_operator(op, true), items[1].expression);
  } else if (length == 3 && items[0].kind == EXPR_ITEM_NONTERMINAL &&
             items[1].kind == EXPR_ITEM_TERMINAL &&
             binary_symbol(items[1].terminal) != PREC_END &&
             items[2].kind == EXPR_ITEM_NONTERMINAL) {
    result = ast_expr_binary(ast_operator(items[1].terminal, false),
                             items[0].expression, items[2].expression);
  } else {
    return ERR_SYNTAX;
  }

  if (result == NULL)
    return ERR_INTERNAL;
  // Hotový uzel převezme podstromy z redukce. Při chybě zůstávají
  // na zásobníku a uvolní je expr_stack_destroy.
  stack->items[position] =
      (ExprStackItem){.kind = EXPR_ITEM_NONTERMINAL, .expression = result};
  stack->count = position + 1;
  return ERR_OK;
}

/** Určí skupinu uloženého terminálu podle jeho místa na zásobníku. */
static PrecedenceSymbol stack_symbol(const ExprStack *stack, size_t index) {
  TokenKind kind = stack->items[index].terminal;
  if (kind == TOKEN_LPAREN)
    return PREC_OPEN;
  if (kind == TOKEN_RPAREN)
    return PREC_CLOSE;
  if (is_operand_token(kind))
    return PREC_OPERAND;
  if (kind == TOKEN_NOT ||
      (is_unary_operator(kind) && index > 0 &&
       stack->items[index - 1].kind != EXPR_ITEM_NONTERMINAL))
    return PREC_UNARY;
  return binary_symbol(kind);
}

/** Převede vstup do skupiny tabulky. Vnější oddělovače představují $. */
static PrecedenceSymbol input_symbol(const Token *token, bool expect_operand,
                                     size_t depth, bool with_primary) {
  TokenKind kind = token->kind;
  if (with_primary && !expect_operand) {
    // Blokový operand už mohl spotřebovat EOL. Token if může začínat
    // podmínku generátoru nebo větve case. Slova rozsahu čte parser.
    if (token->starts_logical_line || kind == TOKEN_IF)
      return PREC_END;
    if (kind == TOKEN_IDENTIFIER && token->text != NULL &&
        (strcmp(token->text, "to") == 0 || strcmp(token->text, "until") == 0 ||
         strcmp(token->text, "by") == 0))
      return PREC_END;
  }
  if (kind == TOKEN_NOT || (expect_operand && is_unary_operator(kind)))
    return PREC_UNARY;
  if (kind == TOKEN_LPAREN)
    return with_primary ? PREC_OPERAND : PREC_OPEN;
  if (kind == TOKEN_RPAREN)
    return depth > 0 ? PREC_CLOSE : PREC_END;
  if (is_operand_token(kind) ||
      (with_primary &&
       (kind == TOKEN_LIST || kind == TOKEN_INTERPOLATION_START ||
        kind == TOKEN_IF || kind == TOKEN_WILDCARD)))
    return PREC_OPERAND;
  return binary_symbol(kind);
}

/** Převezme od parseru složený operand jako jediný terminál i. */
static ErrorCode shift_primary(ExprStack *stack,
                               ExprPrimaryParser parse_primary, void *context) {
  ExprStackItem item = {.kind = EXPR_ITEM_TERMINAL,
                        .terminal = TOKEN_IDENTIFIER};
  ErrorCode error = parse_primary(context, &item.expression);
  if (error != ERR_OK)
    return error;
  if (item.expression == NULL)
    return ERR_INTERNAL;
  error = expr_stack_push(stack, item);
  if (error != ERR_OK)
    ast_expr_free(item.expression);
  return error;
}

/** Porovnává nejvyšší terminál na zásobníku s aktuálním vstupem. */
ErrorCode expr_parse_with_primary(TokenStream *stream, AstExpr **out,
                                  ExprPrimaryParser parse_primary,
                                  void *primary_context) {
  if (stream == NULL || out == NULL || *out != NULL || stream->next == NULL)
    return ERR_INTERNAL;
  if (stream->error != ERR_OK)
    return stream->error;
  if (!stream->started)
    return ERR_INTERNAL;

  ExprStack stack;
  expr_stack_init(&stack);
  ExprStackItem bottom = {.kind = EXPR_ITEM_TERMINAL, .terminal = TOKEN_EOF};
  ErrorCode error = expr_stack_push(&stack, bottom);
  bool expect_operand = true;
  size_t depth = 0;
  while (error == ERR_OK) {
    size_t top = top_terminal(&stack);
    PrecedenceSymbol incoming = input_symbol(&stream->current, expect_operand,
                                             depth, parse_primary != NULL);
    char relation = precedence_table[stack_symbol(&stack, top)][incoming];

    if (relation == '<' || relation == '=') {
      if (relation == '<')
        error = mark_handle(&stack, top + 1);
      if (error != ERR_OK)
        break;
      // Seskupení, lambdu nebo volání může parser dodat už jako celý operand.
      if (incoming == PREC_OPERAND && parse_primary != NULL)
        error = shift_primary(&stack, parse_primary, primary_context);
      else
        error = expr_shift(stream, &stack);
      if (incoming == PREC_OPEN)
        ++depth;
      else if (incoming == PREC_CLOSE)
        --depth;
      expect_operand = incoming != PREC_OPERAND && incoming != PREC_CLOSE;
    } else if (relation == '>') {
      // Redukce se ještě jednou podívá na stejný vstupní token.
      error = expr_reduce(&stack);
    } else if (relation == 'A' && stack.count == 2 &&
               stack.items[1].kind == EXPR_ITEM_NONTERMINAL) {
      // Po přijetí ($, $) si volající převezme E. Oddělovač zůstane v proudu.
      ExprStackItem result;
      error = expr_stack_pop(&stack, &result);
      if (error == ERR_OK)
        *out = result.expression;
      break;
    } else {
      error = ERR_SYNTAX;
    }
  }
  expr_stack_destroy(&stack);
  return error;
}

/** Zpracuje základní výrazy samostatně, bez parseru složených operandů.
 * AI (Codex)*/
ErrorCode expr_parse(TokenStream *stream, AstExpr **out) {
  return expr_parse_with_primary(stream, out, NULL, NULL);
}
