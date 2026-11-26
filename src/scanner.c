/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: scanner.c
 * Popis: Lexikální analyzátor (konečný automat).
 * Autoři: Terézia Mizeráková (xmizert00), Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "scanner.h"

#include <limits.h>
#include <math.h> // AI (Codex)
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/** Stav jednoho interpolovaného řetězce. Vložený výraz může otevřít další.
 * AI (Codex)*/
struct ScannerInterpolation {
  bool multiline;
  bool
      ended; /**< Uvozovky už byly načteny. Po textu ještě zbývá vydat konec. */
  bool in_expression;
  /* Hodnoty vnějšího výrazu se obnoví po uzavírací složené závorce. */
  size_t previous_depth;
  size_t previous_indentation;
  ScannerInterpolation *outer;
};

/** Inicializuje stav na pozici 1:1. Vstupní soubor dál vlastní volající. */
ErrorCode scanner_init(Scanner *scanner, FILE *input) {
  if (scanner == NULL || input == NULL)
    return ERR_INTERNAL;
  *scanner =
      (Scanner){.input = input, .line = 1, .column = 1, .at_line_start = true};
  return ERR_OK;
}

/** Načte nejvýše dva znaky dopředu bez změny pozice čtení. */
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

/** Spotřebuje první znak z vyrovnávací paměti. EOF zůstává dostupný. */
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

/** Vyprázdní text lexému a ponechá přidělenou paměť pro další token. */
void scanner_text_clear(Scanner *scanner) {
  if (scanner == NULL)
    return;
  scanner->text_length = 0;
  if (scanner->text != NULL)
    scanner->text[0] = '\0';
}

/** Připojí bajt a ukončovací nulu. Potřebnou kapacitu ověří před alokací. */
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

/** Rozpozná číslici ASCII nezávisle na nastavení prostředí. */
bool is_digit(int c) { return c >= '0' && c <= '9'; }

/** Rozpozná malé nebo velké písmeno ASCII. */
bool is_letter(int c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
/** Určí, zda znak může pokračovat v identifikátoru. */
bool is_id_char(int c) { return is_letter(c) || is_digit(c) || c == '_'; }

/** Spotřebuje znak a přidá ho do textu aktuálního lexému. */
ErrorCode take_append(Scanner *scanner) {
  int ch;
  ErrorCode error = scanner_take(scanner, &ch);
  if (error != ERR_OK)
    return error;
  return scanner_text_append(scanner, ch);
}

/** Spotřebuje znak bez uložení do textu lexému. */
ErrorCode skip_char(Scanner *scanner) {
  int ch;
  return scanner_take(scanner, &ch);
}

/** Dokončí běžný token. Příznaky začátku řádku už v něm byly uloženy. */
ErrorCode finish(Scanner *scanner, Token *out, TokenKind kind) {
  out->kind = kind;
  scanner->at_line_start = false;
  scanner->line_break_pending = false;
  return ERR_OK;
}

/** Zpřístupní dvojici nadcházejících znaků bez jejich spotřebování. */
ErrorCode peek_two(Scanner *scanner, int *a, int *b) {
  ErrorCode error = scanner_peek(scanner, 0, a);
  if (error != ERR_OK)
    return error;
  return scanner_peek(scanner, 1, b);
}

/** Přeskočí blokový komentář včetně vnořených a zaznamená případný LF. */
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
    if (a == EOF)
      return ERR_LEXICAL; /* Komentář nebyl před EOF uzavřen. */
    if (a == '/' && b == '*') {
      scanner->comment_depth++;
      skip_char(scanner);
      error = skip_char(scanner);
    } else if (a == '*' && b == '/') {
      scanner->comment_depth--;
      skip_char(scanner);
      error = skip_char(scanner);
    } else {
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

// AI (Codex), prompt: "Minimalne oprav overene okrajove chyby lexeru."
// AI (Codex): Počítáme mezery a zaznamenáme tabulátor pro pozdější kontrolu.
static ErrorCode measure_indentation(Scanner *scanner, // AI (Codex)
                                     size_t *indent,   // AI (Codex)
                                     bool *has_tab) {  // AI (Codex)
  size_t spaces = 0;
  *has_tab = false; // AI (Codex)
  int a;            // AI (Codex)
  for (;;) {
    ErrorCode error = scanner_peek(scanner, 0, &a);
    if (error != ERR_OK)
      return error;
    if (a == ' ')
      spaces++;
    else if (a == '\t')
      *has_tab = true; // AI (Codex)
    else if (a != '\r')
      break;
    error = skip_char(scanner);
    if (error != ERR_OK)
      return error;
  }
  *indent = spaces;
  return ERR_OK;
}

/** Zpracuje mezery, odsazení a komentáře před příštím lexémem.
 * Nastaví ready, pokud předal EOL za neprázdným logickým řádkem.
 * Uvnitř závorek si fyzický LF zapamatuje pro kontrolu koncové čárky. */
static ErrorCode scan_layout(Scanner *scanner, Token *out, bool *ready) {
  *ready = false;
  bool must_end = false;
  bool tab_indent = false;       // AI (Codex)
  bool bad_continuation = false; // AI (Codex)
  for (;;) {
    ErrorCode error;
    int a, b;
    if (scanner->column == 1) {
      size_t indent;
      error = measure_indentation(scanner, &indent, &tab_indent); // AI (Codex)
      if (error != ERR_OK)
        return error;
      // AI (Codex): Uvnitř závorek musí být pokračovací řádek víc odsazený.
      if (scanner->parenthesis_depth == 0)
        scanner->logical_indentation = indent;
      else                                                         // AI (Codex)
        bad_continuation = indent <= scanner->logical_indentation; // AI (Codex)
    }
    error = peek_two(scanner, &a, &b);
    if (error != ERR_OK)
      return error;

    if (a == ' ' || a == '\t' || a == '\r') {
      error = skip_char(scanner);
    } else if (a == '/' && b == '/') {
      while (a != '\n' && a != EOF) {
        error = skip_char(scanner);
        if (error != ERR_OK)
          return error;
        error = scanner_peek(scanner, 0, &a);
        if (error != ERR_OK)
          return error;
      }
    } else if (a == '/' && b == '*') {
      bool had_newline = false;
      error = skip_block_comment(scanner, &had_newline);
      // AI (Codex): Za víceřádkovým komentářem nesmí následovat token.
      if (had_newline) // AI (Codex)
        must_end = true;
    } else if (a == '\n') {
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
      tab_indent = false;       // AI (Codex)
      bad_continuation = false; // AI (Codex)
    } else if (a == EOF) {
      if (scanner->parenthesis_depth == 0 && !scanner->at_line_start) {
        *out = (Token){.kind = TOKEN_EOL,
                       .line = scanner->line,
                       .column = scanner->column,
                       .indentation = scanner->logical_indentation};
        scanner->at_line_start = true;
        *ready = true;
      }
      return ERR_OK;
    } else {
      // AI (Codex): U řádku bez tokenů se odsazení nekontroluje.
      if (must_end || tab_indent || bad_continuation) // AI (Codex)
        return ERR_LEXICAL;                           // AI (Codex)
      return ERR_OK;                                  // AI (Codex)
    }
    if (error != ERR_OK)
      return error;
  }
}

/** Dvojice přesného zápisu klíčového slova a odpovídajícího tokenu. */
typedef struct {
  const char *word;
  TokenKind kind;
} Keyword;

/* AI (Codex)*/
const Keyword keywords[] = {
    {"import", TOKEN_IMPORT},   {"def", TOKEN_DEF},
    {"val", TOKEN_VAL},         {"var", TOKEN_VAR},
    {"if", TOKEN_IF},           {"then", TOKEN_THEN},
    {"else", TOKEN_ELSE},       {"while", TOKEN_WHILE},
    {"do", TOKEN_DO},           {"return", TOKEN_RETURN},
    {"Int", TOKEN_INT},         {"Double", TOKEN_DOUBLE},
    {"String", TOKEN_STRING},   {"Unit", TOKEN_UNIT},
    {"Boolean", TOKEN_BOOLEAN}, {"for", TOKEN_FOR},
    {"type", TOKEN_TYPE},       {"case", TOKEN_CASE},
    {"class", TOKEN_CLASS},     {"match", TOKEN_MATCH},
    {"List", TOKEN_LIST},       {"extension", TOKEN_EXTENSION},
};

/** Přečte celé slovo a rozliší klíčové slovo, literál, jméno a samotné _. */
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
  // AI (Codex), prompt k rozšířením. Samotné _ je token pro vzor match.
  if (strcmp(scanner->text, "_") == 0)
    return finish(scanner, out, TOKEN_WILDCARD);
  out->text = scanner->text;
  for (size_t i = 0; i < sizeof keywords / sizeof keywords[0]; i++) {
    if (strcmp(scanner->text, keywords[i].word) == 0)
      return finish(scanner, out, keywords[i].kind);
  }
  if (strcmp(scanner->text, "true") == 0 ||
      strcmp(scanner->text, "false") == 0) {
    out->value.boolean = scanner->text[0] == 't';
    return finish(scanner, out, TOKEN_BOOLEAN_LITERAL);
  }
  return finish(scanner, out, TOKEN_IDENTIFIER);
}

/** Uloží souvislou skupinu číslic. Podtržítka mezi nimi přeskočí. */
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
    } else if (ch == '_') {
      while (error == ERR_OK && ch == '_') {
        error = skip_char(scanner);
        if (error == ERR_OK)
          error = scanner_peek(scanner, 0, &ch);
      }
      if (error == ERR_OK && !is_digit(ch))
        return ERR_LEXICAL;
    } else {
      return ERR_OK;
    }
    if (error != ERR_OK)
      return error;
  }
}

/** Zpracuje číslo včetně desetinné části, exponentu a přípony d nebo D. */
static ErrorCode scan_number(Scanner *scanner, Token *out) {
  bool is_double = false;
  int ch, next;
  ErrorCode error = scanner_peek(scanner, 0, &ch);
  if (error != ERR_OK)
    return error;
  if (ch != '.') { /* Zápis .5 nemá celou část. */
    error = read_digits(scanner);
    if (error != ERR_OK)
      return error;
  }
  bool leading_zero = scanner->text_length > 1 && scanner->text[0] == '0';
  error = peek_two(scanner, &ch, &next);
  if (error != ERR_OK)
    return error;
  // Tečka bez následující číslice může patřit k přístupu ke členu.
  if (ch == '.' && is_digit(next)) {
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
  if ((ch == 'e' || ch == 'E') &&
      (is_digit(next) || next == '+' || next == '-')) { /* exponent */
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
  if ((ch == 'd' || ch == 'D') && !is_id_char(next)) { /* Přípona Double. */
    is_double = true;
    error = skip_char(scanner);
    if (error != ERR_OK)
      return error;
  }
  out->text = scanner->text;
  if (is_double) {
    out->value.decimal = strtod(scanner->text, NULL);
    // AI (Codex): Přetečený desetinný literál je lexikální chyba.
    if (!isfinite(out->value.decimal)) // AI (Codex)
      return ERR_LEXICAL;              // AI (Codex)
    return finish(scanner, out, TOKEN_DOUBLE_LITERAL);
  }
  long long value = 0;
  for (size_t i = 0; i < scanner->text_length; ++i) {
    int digit = scanner->text[i] - '0';
    if (value > (LLONG_MAX - digit) / 10)
      return ERR_LEXICAL;
    value = value * 10 + digit;
  }
  // AI (Codex): Počáteční nula je povolená jen pro hodnotu nula.
  if (leading_zero && value != 0) // AI (Codex)
    return ERR_LEXICAL;           // AI (Codex)
  out->value.integer = value;
  return finish(scanner, out, TOKEN_INTEGER_LITERAL);
}
/** Po zpětném lomítku přečte značku a uloží jí odpovídající znak. */
ErrorCode read_escape(Scanner *scanner) {
  int ch;
  ErrorCode error = scanner_take(scanner, &ch);
  if (error != ERR_OK)
    return error;
  switch (ch) {
  case 'n':
    ch = '\n';
    break;
  case 'r':
    ch = '\r';
    break;
  case 't':
    ch = '\t';
    break;
  case '\\':
  case '"':
    break;
  default:
    return ERR_LEXICAL;
  }
  return scanner_text_append(scanner, ch);
}

/* AI (Codex)*/

/** Rozliší běžný, prázdný a víceřádkový řetězec podle úvodních uvozovek. */
static ErrorCode string_open(Scanner *scanner, bool *multiline, bool *ended) {
  int ch;
  *multiline = false;
  *ended = false;
  ErrorCode error = skip_char(scanner); /* " */
  if (error == ERR_OK)
    error = scanner_peek(scanner, 0, &ch);
  if (error != ERR_OK)
    return error;
  if (ch == '"') { /* Dvě nebo tři uvozovky. */
    error = skip_char(scanner);
    if (error == ERR_OK)
      error = scanner_peek(scanner, 0, &ch);
    if (error != ERR_OK)
      return error;
    if (ch == '"') {
      *multiline = true;
      error = skip_char(scanner);
    } else { /* Dvě uvozovky uzavírají prázdný řetězec. */
      *ended = true;
    }
  }
  return error;
}

/** Načte text do uzavíracích uvozovek nebo k další interpolované hodnotě.
 * Dvojici dolarů v interpolaci přepíše na jediný znak. */
static ErrorCode string_text(Scanner *scanner, bool multiline,
                             bool interpolated, bool *ended) {
  int ch;
  for (;;) {
    ErrorCode error = scanner_peek(scanner, 0, &ch);
    if (error != ERR_OK)
      return error;
    if (ch == EOF)
      return ERR_LEXICAL; /* Řetězec nebyl před EOF uzavřen. */
    if (ch > 127)
      return ERR_LEXICAL;
    if (interpolated && ch == '$') {
      int following;
      error = scanner_peek(scanner, 1, &following);
      if (error != ERR_OK)
        return error;
      if (following != '$')
        return ERR_OK;
      error = skip_char(scanner);
      if (error == ERR_OK)
        error = take_append(scanner);
      if (error != ERR_OK)
        return error;
      continue;
    }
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
        // Poslední tři uvozovky uzavírají víceřádkový řetězec.
        size_t content = run >= 3 ? run - 3 : run;
        for (size_t i = 0; i < content && error == ERR_OK; ++i) {
          error = scanner_text_append(scanner, '"');
        }
        if (error != ERR_OK)
          return error;
        if (run >= 3) {
          *ended = true;
          return ERR_OK;
        }
      } else {
        error = take_append(scanner);
        if (error != ERR_OK)
          return error;
      }
    } else if (ch == '"') {
      error = skip_char(scanner);
      *ended = true;
      return error;
    } else if (ch == '\\') {
      error = skip_char(scanner);
      if (error == ERR_OK)
        error = read_escape(scanner);
      if (error != ERR_OK)
        return error;
    } else if (ch == '\n' || ch == '\r' || (ch < 32 && ch != '\t')) {
      return ERR_LEXICAL;
    } else {
      error = take_append(scanner);
      if (error != ERR_OK)
        return error;
    }
  }
}

/** Přečte obyčejný řetězec jako jediný token. */
static ErrorCode scan_string(Scanner *scanner, Token *out) {
  bool multiline, ended;
  ErrorCode error = string_open(scanner, &multiline, &ended);
  if (error == ERR_OK && !ended)
    error = string_text(scanner, multiline, false, &ended);
  if (error != ERR_OK)
    return error;
  out->text = scanner->text == NULL ? "" : scanner->text;
  return finish(scanner, out, TOKEN_STRING_LITERAL);
}

/** Po prefixu s otevře interpolátor a ponechá jeho obsah pro další tokeny. */
static ErrorCode interpolation_open(Scanner *scanner, Token *out) {
  ScannerInterpolation *frame = calloc(1, sizeof(*frame));
  if (frame == NULL)
    return ERR_INTERNAL;
  ErrorCode error = skip_char(scanner);
  if (error == ERR_OK)
    error = string_open(scanner, &frame->multiline, &frame->ended);
  if (error != ERR_OK) {
    free(frame);
    return error;
  }
  frame->outer = scanner->interpolation;
  scanner->interpolation = frame;
  return finish(scanner, out, TOKEN_INTERPOLATION_START);
}

/** Uvolní stav dokončené interpolace a obnoví případnou vnější interpolaci. */
static void interpolation_pop(Scanner *scanner) {
  ScannerInterpolation *frame = scanner->interpolation;
  scanner->interpolation = frame->outer;
  free(frame);
}

/** Vydá jeden token textové části interpolace.
 * Pokud už načetl uzavírací uvozovky, předá konec až po zbývajícím textu. */
static ErrorCode interpolation_next(Scanner *scanner, Token *out) {
  ScannerInterpolation *frame = scanner->interpolation;
  ErrorCode error = ERR_OK;
  if (!frame->ended)
    error = string_text(scanner, frame->multiline, true, &frame->ended);
  if (error != ERR_OK)
    return error;
  if (scanner->text_length != 0) {
    out->text = scanner->text;
    return finish(scanner, out, TOKEN_INTERPOLATION_TEXT);
  }
  if (frame->ended) {
    interpolation_pop(scanner);
    return finish(scanner, out, TOKEN_INTERPOLATION_END);
  }

  int ch;
  error = skip_char(scanner); /* $ */
  if (error == ERR_OK)
    error = scanner_peek(scanner, 0, &ch);
  if (error != ERR_OK)
    return error;
  if (ch == '{') {
    error = skip_char(scanner);
    if (error != ERR_OK)
      return error;
    // Uvnitř ${...} lexujeme výraz včetně případných odsazených větví.
    frame->previous_depth = scanner->parenthesis_depth;
    frame->previous_indentation = scanner->logical_indentation;
    scanner->parenthesis_depth = 0;
    frame->in_expression = true;
    return finish(scanner, out, TOKEN_INTERPOLATION_EXPRESSION);
  }
  if (!is_letter(ch) && ch != '_')
    return ERR_LEXICAL;
  error = scan_identifier(scanner, out);
  if (error != ERR_OK)
    return error;
  if (out->kind != TOKEN_IDENTIFIER)
    return ERR_LEXICAL;
  out->kind = TOKEN_INTERPOLATION_IDENTIFIER;
  return ERR_OK;
}

/** Doplní druhý znak složeného operátoru, pokud odpovídá expected.
 * Jinak ponechá tento znak pro další token a vydá jednoznakovou variantu. */
ErrorCode pair(Scanner *scanner, Token *out, int expected, TokenKind with,
               TokenKind without) {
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

/** Rozpozná operátor, oddělovač nebo anotaci @main.
 * Závorky současně řídí, zda fyzický konec řádku vytvoří EOL.
 * AI (Codex) doplnil ++, <-, =>, | a hranaté závorky podle promptu
 * k rozšířením v hlavičce. */
static ErrorCode scan_operator(Scanner *scanner, Token *out) {
  int ch;
  ErrorCode error = scanner_take(scanner, &ch);
  if (error != ERR_OK)
    return error;
  switch (ch) {
  case '.':
    return finish(scanner, out, TOKEN_DOT);
  case '*':
    return finish(scanner, out, TOKEN_STAR);
  case ':':
    return finish(scanner, out, TOKEN_COLON);
  case ',':
    return finish(scanner, out, TOKEN_COMMA);
  case ';':
    return finish(scanner, out, TOKEN_SEMICOLON);
  case '+':
    return pair(scanner, out, '+', TOKEN_CONCAT, TOKEN_PLUS);
  case '-':
    return finish(scanner, out, TOKEN_MINUS);
  case '/':
    return finish(scanner, out, TOKEN_SLASH);
  case '(':
    scanner->parenthesis_depth++;
    return finish(scanner, out, TOKEN_LPAREN);
  case ')':
    if (scanner->parenthesis_depth > 0)
      scanner->parenthesis_depth--;
    return finish(scanner, out, TOKEN_RPAREN);
  case '[':
    scanner->parenthesis_depth++;
    return finish(scanner, out, TOKEN_LBRACKET);
  case ']':
    if (scanner->parenthesis_depth > 0)
      scanner->parenthesis_depth--;
    return finish(scanner, out, TOKEN_RBRACKET);
  case '=': {
    int next;
    error = scanner_peek(scanner, 0, &next);
    if (error != ERR_OK)
      return error;
    if (next == '>')
      return pair(scanner, out, '>', TOKEN_ARROW, TOKEN_EQUAL);
    return pair(scanner, out, '=', TOKEN_EQUAL_EQUAL, TOKEN_EQUAL);
  }
  case '<': {
    int next;
    error = scanner_peek(scanner, 0, &next);
    if (error != ERR_OK)
      return error;
    if (next == '-')
      return pair(scanner, out, '-', TOKEN_GENERATOR, TOKEN_LESS);
    return pair(scanner, out, '=', TOKEN_LESS_EQUAL, TOKEN_LESS);
  }
  case '>':
    return pair(scanner, out, '=', TOKEN_GREATER_EQUAL, TOKEN_GREATER);
  case '!':
    return pair(scanner, out, '=', TOKEN_NOT_EQUAL, TOKEN_NOT);
  case '|':
    return pair(scanner, out, '|', TOKEN_OR, TOKEN_PIPE);
  case '&': {
    int next;
    error = scanner_peek(scanner, 0, &next);
    if (error != ERR_OK)
      return error;
    if (next != ch)
      return ERR_LEXICAL;
    error = skip_char(scanner);
    if (error != ERR_OK)
      return error;
    return finish(scanner, out, TOKEN_AND);
  }
  case '@': {
    int next;
    error = scanner_peek(scanner, 0, &next);
    while (error == ERR_OK && is_id_char(next)) {
      error = take_append(scanner);
      if (error == ERR_OK)
        error = scanner_peek(scanner, 0, &next);
    }
    if (error != ERR_OK)
      return error;
    // AI (Codex): U samotného @ na začátku může být text stále NULL.
    if (scanner->text == NULL ||            // AI (Codex)
        strcmp(scanner->text, "main") != 0) // AI (Codex)
      return ERR_LEXICAL;
    return finish(scanner, out, TOKEN_MAIN);
  }
  default:
    return ERR_LEXICAL; /* Neznámý znak mimo řetězec. */
  }
}

/** Načte jediný token pro společné rozhraní TokenSource.
 * Text interpolace čte přímo. Ve vloženém výrazu znovu zpracuje odsazení.
 * AI (Codex)*/
ErrorCode scanner_next(void *context, Token *out) {
  Scanner *scanner = context;
  if (scanner == NULL || scanner->input == NULL || out == NULL)
    return ERR_INTERNAL;
  bool in_string =
      scanner->interpolation != NULL && !scanner->interpolation->in_expression;
  ErrorCode error;
  if (!in_string) {
    bool ready;
    error = scan_layout(scanner, out, &ready);
    if (error != ERR_OK || ready)
      return error;
  }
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
  if (in_string)
    return interpolation_next(scanner, out);
  if (scanner->interpolation != NULL) {
    if (ch == EOF)
      return ERR_LEXICAL;
    if (ch == '}') {
      error = skip_char(scanner);
      if (error != ERR_OK)
        return error;
      scanner->parenthesis_depth = scanner->interpolation->previous_depth;
      scanner->logical_indentation =
          scanner->interpolation->previous_indentation;
      scanner->interpolation->in_expression = false;
      return finish(scanner, out, TOKEN_INTERPOLATION_CLOSE);
    }
  }
  // Čtečky doplní druh a hodnotu tokenu a posunou stav logického řádku.
  if (ch == EOF) {
    out->kind = TOKEN_EOF;
    return ERR_OK;
  }
  if (ch == 's') {
    int next;
    error = scanner_peek(scanner, 1, &next);
    if (error != ERR_OK)
      return error;
    if (next == '"')
      return interpolation_open(scanner, out);
  }
  if (is_letter(ch) || ch == '_')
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

/** Uvolní paměť scanneru včetně případných rozpracovaných interpolací. */
void scanner_destroy(Scanner *scanner) {
  if (scanner == NULL)
    return;
  // AI (Codex)
  while (scanner->interpolation != NULL)
    interpolation_pop(scanner);
  free(scanner->text);
  *scanner = (Scanner){0};
} // AI (Codex)
