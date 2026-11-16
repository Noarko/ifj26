/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: parser_prefix_test.c
 * Popis: Ověření prologu a hlavičky funkce bez scanneru.
 * Autoři: TODO jméno (xlogin00)
 */

// Keep test checks active even if the caller builds with -DNDEBUG.
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "parser.h"

#define TOKEN(name) {.kind = PARSER_TOKEN_##name}
#define IDENT(name) {.kind = PARSER_TOKEN_IDENTIFIER, .text = name}
#define PROLOG IDENT("ifj26"), TOKEN(DOT), TOKEN(STAR), TOKEN(EOL)
#define ARRAY_LEN(array) (sizeof(array) / sizeof((array)[0]))

typedef struct {
  const ParserToken *tokens;
  size_t count;
  size_t pos;
  char text[32];
} Fixture;

/** Reuses the lexeme buffer as a streaming scanner may do. */
static ErrorCode fixture_next(void *context, ParserToken *out) {
  Fixture *fixture = context;
  if (fixture->pos == fixture->count) {
    *out = (ParserToken)TOKEN(EOF);
    return ERR_OK;
  }
  *out = fixture->tokens[fixture->pos++];
  if (out->text != NULL) {
    assert(strlen(out->text) < sizeof(fixture->text));
    strcpy(fixture->text, out->text);
    out->text = fixture->text;
  } else {
    fixture->text[0] = '\0';
  }
  return ERR_OK;
}

/** A separate-line annotation, explicit return type and untouched body. */
static void parses_main_header_without_reading_body(void) {
  const ParserToken tokens[] = {TOKEN(IMPORT), PROLOG,        TOKEN(MAIN),
                                TOKEN(EOL),    TOKEN(DEF),    IDENT("run"),
                                TOKEN(LPAREN), TOKEN(RPAREN), TOKEN(COLON),
                                TOKEN(UNIT),   TOKEN(EQUAL),  TOKEN(EOL)};
  Fixture fixture = {.tokens = tokens, .count = ARRAY_LEN(tokens)};
  AstFunctionHeader header = {0};

  assert(parser_parse_prefix(fixture_next, &fixture, &header) == ERR_OK);
  assert(header.is_main);
  assert(strcmp(header.name, "run") == 0);
  assert(header.parameters == NULL);
  assert(header.return_type == AST_TYPE_UNIT);
  assert(fixture.pos == ARRAY_LEN(tokens) - 1);
  ast_function_header_free(&header);
}

/** Names survive scanner buffer reuse; the type may be omitted. */
static void
keeps_ordered_parameters_and_accepts_multiline_trailing_comma(void) {
  const ParserToken tokens[] = {
      TOKEN(IMPORT),
      PROLOG,
      TOKEN(DEF),
      IDENT("combine"),
      TOKEN(LPAREN),
      IDENT("left"),
      TOKEN(COLON),
      TOKEN(INT),
      TOKEN(COMMA),
      IDENT("tag"),
      TOKEN(COLON),
      TOKEN(STRING),
      TOKEN(COMMA),
      {.kind = PARSER_TOKEN_RPAREN, .preceded_by_line_break = true},
      TOKEN(EQUAL)};
  Fixture fixture = {.tokens = tokens, .count = ARRAY_LEN(tokens)};
  AstFunctionHeader header = {0};

  assert(parser_parse_prefix(fixture_next, &fixture, &header) == ERR_OK);
  assert(!header.is_main);
  assert(strcmp(header.name, "combine") == 0);
  assert(header.return_type == AST_TYPE_UNSPECIFIED);
  const AstParameter *first = header.parameters;
  assert(first != NULL && first->next != NULL && first->next->next == NULL);
  assert(strcmp(first->name, "left") == 0 && first->type == AST_TYPE_INT);
  assert(strcmp(first->next->name, "tag") == 0 &&
         first->next->type == AST_TYPE_STRING);
  ast_function_header_free(&header);
}

/** Invalid input must not hand a partially constructed header to the caller. */
static void expect_syntax_error(const ParserToken *tokens, size_t count) {
  Fixture fixture = {.tokens = tokens, .count = count};
  AstFunctionHeader header = {0};

  assert(parser_parse_prefix(fixture_next, &fixture, &header) == ERR_SYNTAX);
  assert(header.name == NULL && header.parameters == NULL);
}

/** Both the import keyword and the prescribed module name are required. */
static void rejects_missing_or_incorrect_prolog(void) {
  const ParserToken missing[] = {TOKEN(DEF), IDENT("run")};
  const ParserToken wrong[] = {TOKEN(IMPORT), IDENT("other"), TOKEN(DOT),
                               TOKEN(STAR), TOKEN(EOL)};
  expect_syntax_error(missing, ARRAY_LEN(missing));
  expect_syntax_error(wrong, ARRAY_LEN(wrong));
}

/** A trailing comma on the same physical line as ')' is invalid. */
static void rejects_same_line_trailing_comma(void) {
  const ParserToken tokens[] = {TOKEN(IMPORT), PROLOG,        TOKEN(DEF),
                                IDENT("f"),    TOKEN(LPAREN), IDENT("x"),
                                TOKEN(COLON),  TOKEN(INT),    TOKEN(COMMA),
                                TOKEN(RPAREN), TOKEN(EQUAL)};
  expect_syntax_error(tokens, ARRAY_LEN(tokens));
}

/** EOF after the type is not a complete function header. */
static void rejects_header_without_equal(void) {
  const ParserToken tokens[] = {TOKEN(IMPORT), PROLOG,       TOKEN(MAIN),
                                TOKEN(DEF),    IDENT("run"), TOKEN(LPAREN),
                                TOKEN(RPAREN), TOKEN(COLON), TOKEN(UNIT)};
  expect_syntax_error(tokens, ARRAY_LEN(tokens));
}

/** Runs only the parser milestone; no scanner or interpreter is linked. */
int main(void) {
  parses_main_header_without_reading_body();
  keeps_ordered_parameters_and_accepts_multiline_trailing_comma();
  rejects_missing_or_incorrect_prolog();
  rejects_same_line_trailing_comma();
  rejects_header_without_equal();
  puts("parser prefix: 5 tests passed");
  return 0;
}
