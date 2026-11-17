/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: scanner.c
 * Popis: Lexikální analyzátor (konečný automat).
 * Autoři: TODO Jméno Příjmení (xlogin00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "scanner.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/** Initializes storage; the caller keeps ownership of input. */
ErrorCode scanner_init(Scanner *scanner, FILE *input) {
  if (scanner == NULL || input == NULL)
    return ERR_INTERNAL;
  *scanner =
      (Scanner){.input = input, .line = 1, .column = 1, .at_line_start = true};
  return ERR_OK;
}

/** Buffers at most two characters without changing the consumed position. */
ErrorCode scanner_peek(Scanner *scanner, size_t distance, int *out) {
  if (scanner == NULL || scanner->input == NULL || out == NULL || distance >= 2)
    return ERR_INTERNAL;
  while (scanner->lookahead_count <= distance) {
    int ch = scanner->lookahead_count != 0 &&
                     scanner->lookahead[scanner->lookahead_count - 1] == EOF
                 ? EOF
                 : fgetc(scanner->input);
    if (ch == EOF && ferror(scanner->input))
      return ERR_INTERNAL;
    scanner->lookahead[scanner->lookahead_count++] = ch;
  }
  *out = scanner->lookahead[distance];
  return ERR_OK;
}

/** Removes the first buffered byte, preserving a cached EOF. */
ErrorCode scanner_take(Scanner *scanner, int *out) {
  ErrorCode error = scanner_peek(scanner, 0, out);
  if (error != ERR_OK || *out == EOF)
    return error;
  for (size_t i = 1; i < scanner->lookahead_count; ++i)
    scanner->lookahead[i - 1] = scanner->lookahead[i];
  scanner->lookahead_count--;
  if (*out == '\n') {
    scanner->line++;
    scanner->column = 1;
  } else {
    scanner->column++;
  }
  return ERR_OK;
}

/** Starts a fresh lexeme without allocating another buffer. */
void scanner_text_clear(Scanner *scanner) {
  if (scanner == NULL)
    return;
  scanner->text_length = 0;
  if (scanner->text != NULL)
    scanner->text[0] = '\0';
}

/** Grows safely and always terminates the stored text. */
ErrorCode scanner_text_append(Scanner *scanner, int ch) {
  if (scanner == NULL || ch < 0 || ch > UCHAR_MAX ||
      scanner->text_length > SIZE_MAX - 2)
    return ERR_INTERNAL;
  size_t needed = scanner->text_length + 2;
  if (needed > scanner->text_capacity) {
    size_t capacity = scanner->text_capacity != 0 ? scanner->text_capacity : 32;
    while (capacity < needed) {
      if (capacity > SIZE_MAX / 2) {
        capacity = needed;
        break;
      }
      capacity *= 2;
    }
    char *text = realloc(scanner->text, capacity);
    if (text == NULL)
      return ERR_INTERNAL;
    scanner->text = text;
    scanner->text_capacity = capacity;
  }
  scanner->text[scanner->text_length++] = (char)ch;
  scanner->text[scanner->text_length] = '\0';
  return ERR_OK;
}

bool is_digit(int c) {
    return c >= '0' && c <= '9';
}
bool is_letter(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
bool is_id_char(int c) {
    return is_letter(c) || is_digit(c) || c == '_';
}

ErrorCode take_append(Scanner *scanner) {
    int ch;
    ErrorCode error = scanner_take(scanner, &ch);
    if (error != ERR_OK)
        return error;
    return scanner_text_append(scanner, ch);
}

ErrorCode skip_char(Scanner *scanner) {
    int ch;
    return scanner_take(scanner, &ch);
}

ErrorCode finish(Scanner *scanner, Token *out, TokenKind kind) {
    out->kind = kind;
    scanner->at_line_start = false;
    scanner->line_break_pending = false;
    return ERR_OK;
}

ErrorCode peek_two(Scanner *scanner, int *a, int *b) {
    ErrorCode error = scanner_peek(scanner, 0, a);
    if (error != ERR_OK)
        return error;
    return scanner_peek(scanner, 1, b);
}

ErrorCode skip_block_comment(Scanner *scanner, bool *had_newline) {
    ErrorCode error = skip_char(scanner); /* '/' */
    if (error == ERR_OK)
        error = skip_char(scanner); /* '*' */
    if (error != ERR_OK)
        return error;
    scanner->comment_depth = 1;
    while (scanner->comment_depth > 0) {
        int a, b;
        error = peek_two(scanner, &a, &b);
        if (error != ERR_OK)
            return error;
        if(a == EOF)
            return ERR_LEXICAL; /* neukonceny komentar */
        if(a == '/' && b == '*') {
            scanner->comment_depth++;
            skip_char(scanner);
            error = skip_char(scanner);
        }
        else if (a == '*' && b == '/') {
            scanner->comment_depth--;
            skip_char(scanner);
            error = skip_char(scanner);
        }
        else {
            if (a == '\n') {
                *had_newline = true;
                scanner->line_break_pending = true;
            }
            error = skip_char(scanner);
        }
        if (error != ERR_OK)
            return error;
    }
    return ERR_OK;
}

ErrorCode measure_indentation(Scanner *scanner, size_t *indent) {
    size_t spaces = 0;
    bool tab = false;
    int a, b;
    for (;;) {
        ErrorCode error = scanner_peek(scanner, 0, &a);
        if (error != ERR_OK)
            return error;
        if (a == ' ')
            spaces++;
        else if (a =='\t')
            tab = true;
        else if (a != '\r')
            break;
        error = skip_char(scanner);
        if (error != ERR_OK)
            return error;
    }
    ErrorCode error = peek_two(scanner, &a, &b);
    if (error != ERR_OK)
        return error;
    bool empty = a == '\n' || a == EOF || (a == '/' && (b =='/' || b == '*'));
    if (tab && !empty)
        return ERR_LEXICAL;
    *indent = spaces;
    return ERR_OK;
}

/** Whitespace, indentation and comments.
 * Set ready for a completed EOL token; otherwise stop before the next lexeme.
 * EOL sa vracia len na konci neprazdneho logickeho riadku mimo zatvoriek. */
static ErrorCode scan_layout(Scanner *scanner, Token *out, bool *ready) {
    *ready = false;
    bool must_end = false;
    for (;;) {
        ErrorCode error;
        int a, b;
        if (scanner->column == 1) {
            size_t indent;
            error = measure_indentation(scanner, &indent);
            if (error != ERR_OK)
                return error;
            int first, second;
            error = peek_two(scanner, &first, &second);
            if (error != ERR_OK)
                return error;
            bool real_token = first != '\n' && first != EOF &&
                            !(first == '/' && (second == '/' || second == '*'));
            if (scanner->parenthesis_depth == 0)
                scanner->logical_indentation = indent;
            else if (real_token && first != ')' && indent <= scanner->logical_indentation)
                return  ERR_LEXICAL;
        }
        error = peek_two(scanner, &a, &b);
        if (error != ERR_OK)
            return error;

        if (a == ' ' || a == '\t' || a == '\r') {
            error = skip_char(scanner);
        }
        else if (a == '/' && b == '/') {
            while (a != '\n' && a != EOF) {
                error = skip_char(scanner);
                if (error != ERR_OK)
                    return error;
                error = scanner_peek(scanner, 0, &a);
                if (error != ERR_OK)
                    return error;
            }
        }
        else if (a == '/' && b == '*') {
            bool had_newline = false;
            error = skip_block_comment(scanner, &had_newline);
            if (had_newline && scanner->parenthesis_depth == 0)
                must_end = true;
        }
        else if (a == '\n') {
            size_t line = scanner->line, column = scanner->column;
            error = skip_char(scanner);
            if (error != ERR_OK)
                return error;
            scanner->line_break_pending = true;
            if (scanner->parenthesis_depth == 0 && !scanner->at_line_start) {
                *out = (Token){.kind = TOKEN_EOL,
                            .line = line,
                            .column = column,
                            .indentation = scanner->logical_indentation};
                scanner->at_line_start = true;
                *ready = true;
                return ERR_OK;
            }
            must_end = false;
        }
        else if (a == EOF) {
            if (scanner->parenthesis_depth == 0 && !scanner->at_line_start) {
                *out = (Token){.kind = TOKEN_EOL,
                            .line = scanner->line,
                            .column = scanner->column,
                            .indentation = scanner->logical_indentation};
                scanner->at_line_start = true;
                *ready = true;
            }
            return ERR_OK;
        }
        else {
            return must_end ? ERR_LEXICAL : ERR_OK;
        }
        if (error != ERR_OK)
            return error;
    }
}

/* identifiers, keywords */
typedef struct {
    const char *word;
    TokenKind kind;
} Keyword;

const Keyword keywords[] = {{"import", TOKEN_IMPORT}, {"def", TOKEN_DEF}, {"val", TOKEN_VAL},
                            {"var", TOKEN_VAR}, {"if", TOKEN_IF}, {"then", TOKEN_THEN},
                            {"else", TOKEN_ELSE}, {"while", TOKEN_WHILE}, {"do", TOKEN_DO},
                            {"return", TOKEN_RETURN}, {"Int", TOKEN_INT}, {"Double", TOKEN_DOUBLE},
                            {"String", TOKEN_STRING}, {"Unit", TOKEN_UNIT}, {"Boolean", TOKEN_BOOLEAN},
};

const char *const unsupported[] = {"case", "class", "extension", "for", "List", "match", "type"};
/* [A-Za-z_][A-Za-z0-9_]*/
static ErrorCode scan_identifier(Scanner *scanner, Token *out) {
    int ch;
    ErrorCode error = scanner_peek(scanner, 0, &ch);
    while (error == ERR_OK && is_id_char(ch)) {
        error = take_append(scanner);
        if (error == ERR_OK)
            error = scanner_peek(scanner, 0, &ch);
    }
    if (error != ERR_OK)
        return error;
    if (strcmp(scanner->text, "_") == 0)
        return ERR_LEXICAL; /* za '_' musi nasledovat znak*/
    out->text = scanner->text;
    for (size_t i = 0; i < sizeof keywords / sizeof keywords[0]; i++) {
        if (strcmp(scanner->text, keywords[i].word) == 0)
            return finish(scanner, out, keywords[i].kind);
    }
    if (strcmp(scanner->text, "true") == 0 || strcmp(scanner->text, "false") == 0) {
        out->value.boolean = scanner->text[0] == 't';
        return finish(scanner, out, TOKEN_BOOLEAN_LITERAL);
    }
    for (size_t i = 0; i < sizeof unsupported / sizeof unsupported[0]; ++i) {
        if (strcmp(scanner->text, unsupported[i]) == 0)
            return ERR_SYNTAX;
    }
    return finish(scanner, out, TOKEN_IDENTIFIER);
}

/* cisla */
ErrorCode read_digits(Scanner *scanner) {
    int ch;
    ErrorCode error = scanner_peek(scanner, 0, &ch);
    if (error != ERR_OK)
        return error;
    if (!is_digit(ch))
        return ERR_LEXICAL;
    for (;;) {
        error = scanner_peek(scanner, 0, &ch);
        if (error != ERR_OK)
            return error;
        if (is_digit(ch)) {
            error = take_append(scanner);
        }
        else if ( ch == '_') {
            while (error == ERR_OK && ch == '_') {
                error = skip_char(scanner);
                if (error == ERR_OK)
                    error = scanner_peek(scanner, 0, &ch);
            }
            if (error == ERR_OK && !is_digit(ch))
                return ERR_LEXICAL;
        }
        else {
            return ERR_OK;
        }
        if (error != ERR_OK)
            return error;
    }
}

static ErrorCode scan_number(Scanner *scanner, Token *out) {
    bool is_double = false;
    int ch, next;
    ErrorCode error = scanner_peek(scanner, 0, &ch);
    if (error != ERR_OK)
        return error;
    if (ch != '.') { /* cela cast; pri .5 nie je*/
        error = read_digits(scanner);
        if (error != ERR_OK)
            return error;
    }
    bool leading_zero = scanner->text_length > 1 && scanner->text[0] == '0';
    error = peek_two(scanner, &ch, &next);
    if (error != ERR_OK)
        return error;
    if (ch == '.' && is_digit(next)) { /* desatinna cast */
        is_double = true;
        error = take_append(scanner);
        if (error == ERR_OK)
            error = read_digits(scanner);
        if (error != ERR_OK)
            return error;
        error = peek_two(scanner, &ch, &next);
        if (error != ERR_OK)
            return error;
    }
    if ((ch == 'e' || ch == 'E') && (is_digit(next) || next == '+' || next == '-')) { /* exponent */
        is_double = true;
        error = take_append(scanner);
        if (error == ERR_OK && (next == '+' || next == '-'))
            error = take_append(scanner);
        if (error == ERR_OK)
            error = read_digits(scanner);
        if (error != ERR_OK)
            return error;
        error = peek_two(scanner, &ch, &next);
        if (error != ERR_OK)
            return error;
    }
    if ((ch == 'd' || ch == 'D') && !is_id_char(next)) { /* double */
        is_double = true;
        error = skip_char(scanner);
        if (error != ERR_OK)
            return error;
    }
    out->text = scanner->text;
    if (is_double) {
        out->value.decimal = strtod(scanner->text, NULL);
        return finish(scanner, out, TOKEN_DOUBLE_LITERAL);
    }
    if (leading_zero)
        return ERR_LEXICAL;
    long long value = 0;
    for (size_t i = 0; i < scanner->text_length; ++i) {
        int digit = scanner->text[i] - '0';
        if (value > (LLONG_MAX - digit) / 10)
            return ERR_LEXICAL;
        value = value * 10 + digit;
    }
    out->value.integer = value;
    return finish(scanner, out, TOKEN_INTEGER_LITERAL);
}
ErrorCode read_escape(Scanner *scanner) {
    int ch;
    ErrorCode error = scanner_take(scanner, &ch);
    if (error != ERR_OK)
        return error;
    switch (ch) {
    case 'n': ch = '\n'; break;
    case 'r': ch = '\r'; break;
    case 't': ch = '\t'; break;
    case '\\': case '"': break;
    default: return ERR_LEXICAL;
    }
    return scanner_text_append(scanner, ch);
}

/* */
static ErrorCode scan_string(Scanner *scanner, Token *out) {
    int ch;
    ErrorCode error = skip_char(scanner); /* " */
    if (error == ERR_OK)
        error = scanner_peek(scanner, 0, &ch);
    if (error != ERR_OK)
        return error;
    bool multiline = false;
    if (ch == '"') { /* "" alebo """ */
        error = skip_char(scanner);
        if (error == ERR_OK)
            error = scanner_peek(scanner, 0, &ch);
        if (error != ERR_OK)
            return error;
        if (ch == '"') {
            multiline = true;
            error = skip_char(scanner);
        }
        else { /* prazdny retazec */
            out->text = scanner->text;
            return finish(scanner, out, TOKEN_STRING_LITERAL);
        }
        if (error != ERR_OK)
            return error;
    }
    for (;;) {
        error = scanner_peek(scanner, 0, &ch);
        if (error != ERR_OK)
            return error;
        if (ch == EOF)
            return ERR_LEXICAL; /* neukonceny retazec */
        if (ch > 127)
            return ERR_LEXICAL;
        if (multiline) {
            if (ch == '"') {
                size_t run = 0;
                while (ch == '"') {
                    error = skip_char(scanner);
                    if (error == ERR_OK)
                        error = scanner_peek(scanner, 0, &ch);
                    if (error != ERR_OK)
                        return error;
                    run++;
                }
                size_t content = run >= 3 ? run - 3 : run;
                for (size_t i = 0; i < content && error == ERR_OK; ++i){
                    error = scanner_text_append(scanner, '"');
                }
                if (error != ERR_OK)
                    return error;
                if (run >= 3)
                    break;
            }
            else {
                error = take_append(scanner);
                if (error != ERR_OK)
                    return error;
            }
        }
        else if (ch == '"') {
            error = skip_char(scanner);
            if (error != ERR_OK)
                return error;
            break;
        }
        else if (ch == '\\') {
            error = skip_char(scanner);
            if (error == ERR_OK)
                error = read_escape(scanner);
            if (error != ERR_OK)
                return error;
        }
        else if (ch == '\n' || ch == '\r' || (ch < 32 && ch != '\t')) {
            return ERR_LEXICAL;
        }
        else {
            error = take_append(scanner);
            if (error != ERR_OK)
                return error;
        }
    }
    out->text = scanner->text;
    return finish(scanner, out, TOKEN_STRING_LITERAL);
}

/* operatory a oddelovace */
/* ak je dalsi znak `expected`, zje ho a vrati `with`, inak `without`. */
ErrorCode pair(Scanner *scanner, Token *out, int expected, TokenKind with, TokenKind without) {
    int ch;
    ErrorCode error = scanner_peek(scanner, 0, &ch);
    if (error != ERR_OK)
        return error;
    if (ch == expected) {
        error = skip_char(scanner);
        if (error != ERR_OK)
            return error;
        return finish(scanner, out, with);
    }
    return finish(scanner, out, without);
}

static ErrorCode scan_operator(Scanner *scanner, Token *out) {
    int ch;
    ErrorCode error = scanner_take(scanner, &ch);
    if (error != ERR_OK)
        return error;
    switch (ch) {
    case '.': return finish(scanner, out, TOKEN_DOT);
    case '*': return finish(scanner, out, TOKEN_STAR);
    case ':': return finish(scanner, out, TOKEN_COLON);
    case ',': return finish(scanner, out, TOKEN_COMMA);
    case ';': return finish(scanner, out, TOKEN_SEMICOLON);
    case '+': return finish(scanner, out, TOKEN_PLUS);
    case '-': return finish(scanner, out, TOKEN_MINUS);
    case '/': return finish(scanner, out, TOKEN_SLASH);
    case '(':
        scanner->parenthesis_depth++;
        return finish(scanner, out, TOKEN_LPAREN);
    case ')':
        if (scanner->parenthesis_depth > 0)
            scanner->parenthesis_depth--;
        return finish(scanner, out, TOKEN_RPAREN);
    case '=': return pair(scanner, out, '=', TOKEN_EQUAL_EQUAL, TOKEN_EQUAL);
    case '<': return pair(scanner, out, '=', TOKEN_LESS_EQUAL, TOKEN_LESS);
    case '>': return pair(scanner, out, '=', TOKEN_GREATER_EQUAL, TOKEN_GREATER);
    case '!': return pair(scanner, out, '=', TOKEN_NOT_EQUAL, TOKEN_NOT);
    case '&':
    case '|': {
        int next;
        error = scanner_peek(scanner, 0, &next);
        if (error != ERR_OK)
            return error;
        if (next != ch)
            return ERR_LEXICAL;
        error = skip_char(scanner);
        if (error != ERR_OK)
            return error;
        return finish(scanner, out, ch == '&' ? TOKEN_AND : TOKEN_OR);
    }
    case '@': {
        int next;
        error = scanner_peek(scanner, 0, &next);
        while (error == ERR_OK && is_id_char(next)) {
            error = take_append(scanner);
            if(error == ERR_OK)
                error = scanner_peek(scanner, 0, &next);
        }
        if (error != ERR_OK)
            return error;
        if (strcmp(scanner->text, "main") != 0)
            return ERR_LEXICAL;
        return finish(scanner, out, TOKEN_MAIN);
    }
    default:
        return ERR_LEXICAL; /* neznamy znak */
    }
}

/** Entry point for the team's automaton, matching the shared TokenSource. */
ErrorCode scanner_next(void *context, Token *out) {
  Scanner *scanner = context;
  if (scanner == NULL || scanner->input == NULL || out == NULL)
    return ERR_INTERNAL;
  bool ready;
  ErrorCode error = scan_layout(scanner, out, &ready);
  if (error != ERR_OK || ready)
    return error;
  scanner_text_clear(scanner);
  int ch;
  error = scanner_peek(scanner, 0, &ch);
  if (error != ERR_OK)
    return error;
  *out = (Token){.line = scanner->line,
                 .column = scanner->column,
                 .indentation = scanner->logical_indentation,
                 .starts_logical_line = scanner->at_line_start,
                 .preceded_by_line_break = scanner->line_break_pending};
  // Readers fill kind/text/value and maintain the scanner's layout flags.
  if (ch == EOF) {
    out->kind = TOKEN_EOF;
    return ERR_OK;
  }
  if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_')
    return scan_identifier(scanner, out);
  if (ch >= '0' && ch <= '9')
    return scan_number(scanner, out);
  if (ch == '.') {
    int next;
    error = scanner_peek(scanner, 1, &next);
    if (error != ERR_OK)
      return error;
    if (next >= '0' && next <= '9')
      return scan_number(scanner, out);
  }
  if (ch == '"')
    return scan_string(scanner, out);
  return scan_operator(scanner, out);
}

/** Releases text borrowed by tokens, after all consumers have finished. */
void scanner_destroy(Scanner *scanner) {
  if (scanner == NULL)
    return;
  free(scanner->text);
  *scanner = (Scanner){0};
}