/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: expr.h
 * Popis: Precedenční syntaktická analýza výrazů.
 * Autoři: Terézia Mizeráková (xmizert00), Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef EXPR_H
#define EXPR_H

#include "ast.h"
#include "token.h"

typedef enum {
  EXPR_ITEM_TERMINAL,
  EXPR_ITEM_NONTERMINAL,
  EXPR_ITEM_HANDLE,
} ExprStackItemKind;

typedef struct {
  ExprStackItemKind kind;
  TokenKind terminal;
  AstExpr *expression; /**< Podstrom, který položka případně vlastní. */
} ExprStackItem;

typedef struct {
  ExprStackItem *items;
  size_t count;
  size_t capacity;
} ExprStack;

/** Nastaví prázdný zásobník. Paměť přidělí až první vložení. */
void expr_stack_init(ExprStack *stack);

/** Přidá položku na vrchol a při úspěchu převezme její podstrom. */
ErrorCode expr_stack_push(ExprStack *stack, ExprStackItem item);

/** Vrátí ukazatel na vrchol, u prázdného zásobníku NULL.
 * Změna zásobníku může vrácený ukazatel zneplatnit. */
const ExprStackItem *expr_stack_top(const ExprStack *stack);

/** Odebere položku a předá ji do out. Prázdný zásobník vrátí ERR_INTERNAL. */
ErrorCode expr_stack_pop(ExprStack *stack, ExprStackItem *out);

/** Uvolní zásobník i všechny podstromy, které na něm zůstaly po chybě. */
void expr_stack_destroy(ExprStack *stack);

/** Vloží aktuální terminál na zásobník a posune sdílený proud.
 * Text identifikátoru nebo řetězce zkopíruje do AST před dalším čtením.
 * O vhodnosti přesunu vzhledem k prioritám rozhoduje volající.
 * Při chybě načtení dalšího tokenu zůstane vložená položka na zásobníku. */
ErrorCode expr_shift(TokenStream *stream, ExprStack *stack);

/** Zredukuje část nad poslední značkou na jeden výraz a značku odebere.
 * Bez značky zpracuje závorky nebo operaci přímo na vrcholu zásobníku.
 * AI generated (Codex)*/
ErrorCode expr_reduce(ExprStack *stack);

/** Zpracuje základní výraz od aktuálního tokenu ve sdíleném proudu.
 * Závorky uvnitř výrazu spotřebuje. Vnější oddělovač, například čárku,
 * středník, then, do nebo EOL, ponechá v proudu pro nadřazený parser.
 * Volající předá *out == NULL a při úspěchu převezme hotový AST. Při chybě
 * zůstane *out prázdné a vrátí se syntaktická chyba nebo chyba zdroje. */
ErrorCode expr_parse(TokenStream *stream, AstExpr **out);

/* AI (Codex) doplnil níže uvedené rozhraní podle promptu k rozšířením.*/

/** Přečte operand z kontextu volajícího včetně volání a přístupů k členům.
 * Při chybě ponechá *out prázdné. */
typedef ErrorCode (*ExprPrimaryParser)(void *context, AstExpr **out);

/** Použije stejnou precedenční analýzu s operandy dodanými parserem.
 * Funkci parse_primary předá kontext se stejným proudem tokenů.
 * Pokud je parse_primary NULL, zpracuje základní operandy a závorky sám. */
ErrorCode expr_parse_with_primary(TokenStream *stream, AstExpr **out,
                                  ExprPrimaryParser parse_primary,
                                  void *primary_context);

/** Přečte jeden literál nebo jméno a ponechá následující token v proudu. */
ErrorCode expr_parse_term(TokenStream *stream, AstExpr **out);

#endif // EXPR_H
