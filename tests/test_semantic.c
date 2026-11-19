/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * AI (Codex), prompt: "Oprav frontend IFJ26 podle zadání a ověř regresní
 * případy."
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> // AI (Codex)

#include "parser.h"
#include "scanner.h"
#include "semantic.h"

#define MAIN "@main def start(): Unit = ()\n"

typedef struct {
  const char *name;
  const char *body;
  ErrorCode expected;
} TestCase;

// Předá test parseru i sémantice stejně jako vstupní bod překladače.
static ErrorCode analyze(const char *body, AstProgram *program,
                         bool with_prolog) {
  FILE *input = tmpfile();
  if (input == NULL) {
    return ERR_INTERNAL;
  }
  if ((with_prolog && fputs("import ifj26.*\n", input) == EOF) ||
      fputs(body, input) == EOF) {
    fclose(input);
    return ERR_INTERNAL;
  }
  rewind(input);

  Scanner scanner;
  ErrorCode error = scanner_init(&scanner, input);
  if (error == ERR_OK) {
    error = parser_parse(scanner_next, &scanner, program);
    scanner_destroy(&scanner);
  }
  fclose(input);
  return error == ERR_OK ? SEMANTIC_analysis(program) : error;
}

// AI (Codex): Ověří typy i konzistentní přejmenování vlastní funkce.
static bool check_inferred_types(void) {
  const char *source =
      "def readInt() = 1 + 2.0 * 3\n@main def start() =\n" // AI (Codex)
      "  val x = readInt()\n  print(x)\n";                 // AI (Codex)
  AstProgram program = {0};
  bool correct = analyze(source, &program, true) == ERR_OK;
  if (correct) {
    const AstFunction *f = program.functions;
    const AstFunction *start = f->next;
    const AstExpr *sum = f->body.statements->as.expression;
    const AstExpr *call = start->body.statements->as.declaration.initializer;
    const AstExpr *print =
        start->body.last_statement->as.expression; // AI (Codex)
    correct = sum->type == AST_TYPE_DOUBLE &&
              sum->kind == AST_EXPR_BINARY && // AI (Codex)
              sum->as.binary.op == AST_OP_ADD &&
              sum->as.binary.left->type == AST_TYPE_INT &&
              sum->as.binary.right->kind == AST_EXPR_BINARY &&
              sum->as.binary.right->as.binary.op == AST_OP_MULTIPLY &&
              call->type == AST_TYPE_DOUBLE &&
              strcmp(f->header.name, "$readInt") == 0 &&         // AI (Codex)
              strcmp(call->as.call.name, f->header.name) == 0 && // AI (Codex)
              strcmp(print->as.call.name, "print") == 0 &&       // AI (Codex)
              SEMANTIC_analysis(&program) == ERR_OK &&           // AI (Codex)
              strcmp(f->header.name, "$readInt") == 0 &&         // AI (Codex)
              strcmp(call->as.call.name, f->header.name) == 0;   // AI (Codex)
  }
  ast_program_free(&program);
  return correct;
}

// Porovná návratové kódy a zkontroluje typy zapsané do AST.
int main(void) {
  static const TestCase cases[] = {
      {"missing main", "def f(): Int = 1\n", ERR_UNDEFINED},
      {"unknown type", "def f(): Missing = 1\n" MAIN, ERR_UNDEFINED},
      {"tab before inline comment", "@main def f(): Unit =\n\t/* note */ ()\n",
       ERR_LEXICAL},
      {"tab before comment-only line",
       "@main def f(): Unit =\n\t/* note */\n  ()\n", ERR_OK},
      {"token after multiline comment in parentheses",
       "@main def f(): Unit =\n  print(/* note\n    */ 1)\n", ERR_LEXICAL},
      {"invalid continuation after inline comment",
       "@main def f(): Unit =\n  print(\n  /* note */ 1)\n", ERR_LEXICAL},
      {"invalid closing parenthesis indentation",
       "@main def f(): Unit =\n  print(1,\n  )\n", ERR_LEXICAL},
      {"zero-valued integers with leading zero",
       "@main def f(): Unit =\n  print(00)\n  print(0_0)\n", ERR_OK},
      {"nonzero integer with leading zero", "@main def f(): Unit = 01\n",
       ERR_LEXICAL},
      {"floating literal overflow", "@main def f(): Unit = 1e9999\n",
       ERR_LEXICAL},
      {"multiple mains", MAIN "@main def other(): Unit = ()\n",
       ERR_REDEFINITION},
      {"main parameters", "@main def f(x: Int) = ()\n", ERR_CALL},
      {"invalid main result", "@main def f() = 1\n", ERR_TYPE},
      {"inferred main result", "@main def f() = ()\n", ERR_OK},
      {"builtin signatures",
       "@main def f() =\n"
       "  val s = readLine()\n  val i = readInt()\n  val d = readDouble()\n"
       "  val n = toInt(i)\n  val t = toStr(())\n  val len = strLength(s)\n"
       "  val sub = subStr(s, 0, len)\n  val o = ord(s, 0)\n"
       "  val c = chr(n)\n  print(d)\n",
       ERR_OK},
      {"wrong builtin type", "@main def f(): Unit = strLength(1)\n", ERR_CALL},
      {"wrong builtin arity", "@main def f(): Unit = print()\n", ERR_CALL},
      {"unknown function", "@main def f(): Unit = unknown()\n", ERR_UNDEFINED},
      {"function used as a value",
       "def f(): Int = 1\n"
       "@main def start(): Unit = f\n",
       ERR_UNDEFINED},
      {"user function shadows import",
       "def print(x: Int): Int = x\n"
       "@main def start(): Unit =\n  val n: Int = print(1)\n  ()\n",
       ERR_OK},
      {"argument widening",
       "def f(x: Double): Double = x\n"
       "@main def start(): Unit = f(1)\n",
       ERR_OK},
      {"argument narrowing",
       "def f(x: Int): Int = x\n"
       "@main def start(): Unit = f(1.0)\n",
       ERR_CALL},
      {"duplicate parameter", "def f(x: Int, x: Int): Int = x\n" MAIN,
       ERR_REDEFINITION},
      {"duplicate local",
       "@main def start(): Unit =\n  val x = 1\n"
       "  val x = 2\n",
       ERR_REDEFINITION},
      {"parameter redeclared", "def f(x: Int): Int =\n  val x = 2\n  x\n" MAIN,
       ERR_REDEFINITION},
      {"scope shadowing",
       "def f(x: Int): Int =\n  if x < 2 then\n    val x = \"s\"\n"
       "    val y = x + \"!\"\n    return 2\n  else\n    return x\n" MAIN,
       ERR_OK},
      {"scope escape",
       "@main def f(): Unit =\n  while 1 < 2 do\n"
       "    val x = 1\n  print(x)\n",
       ERR_UNDEFINED},
      {"use before declaration",
       "@main def f(): Unit =\n  val y = x\n  val x = 1\n", ERR_UNDEFINED},
      {"assignment to val", "@main def f(): Unit =\n  val x = 1\n  x = 2\n",
       ERR_IMMUTABLE},
      {"assignment to param", "def f(x: Int): Unit =\n  x = 2\n" MAIN,
       ERR_IMMUTABLE},
      {"widening declaration and assignment",
       "@main def f(): Unit =\n  var x: Double = 1\n  x = 2\n", ERR_OK},
      {"narrowing assignment",
       "@main def f(): Unit =\n  var x: Int = 1\n  x = 2.0\n", ERR_TYPE},
      {"mixed arithmetic", "def f(): Double = 7 / 2.0 + 1\n" MAIN, ERR_OK},
      {"mixed comparison",
       "@main def f(): Unit =\n  if 1 == 1.0 then\n"
       "    ()\n  else\n    ()\n",
       ERR_OK},
      {"string order and addition",
       "@main def f(): Unit =\n"
       "  if \"a\" + \"b\" < \"c\" then\n    ()\n  else\n    ()\n",
       ERR_OK},
      {"incompatible arithmetic", "@main def f(): Unit = \"a\" + 1\n",
       ERR_TYPE},
      {"incompatible comparison",
       "@main def f(): Unit =\n"
       "  if \"a\" == 1 then\n    ()\n  else\n    ()\n",
       ERR_TYPE},
      {"condition must be relational",
       "@main def f(): Unit =\n"
       "  while 1 do\n    ()\n",
       ERR_TYPE},
      {"relational chain",
       "@main def f(): Unit =\n"
       "  if 1 < 2 == 2 < 3 then\n    ()\n  else\n    ()\n",
       ERR_SYNTAX},
      {"logical extension disabled",
       "@main def f(): Unit =\n"
       "  if 1 < 2 && 2 < 3 then\n    ()\n  else\n    ()\n",
       ERR_SYNTAX},
      {"cannot store boolean", "@main def f(): Unit =\n  val x = 1 < 2\n",
       ERR_TYPE},
      {"cannot discard boolean outside a condition",
       "@main def f(): Unit =\n  1 < 2\n  ()\n", ERR_TYPE},
      {"forward inferred call",
       "@main def f(): Unit =\n  val n: Int = g()\n"
       "  print(n)\ndef g() = 42\n",
       ERR_OK},
      {"typed mutual recursion",
       "def f(): Int = g()\ndef g(): Int = f()\n" MAIN, ERR_OK},
      {"untyped caller of typed recursion",
       "def f() = g()\n"
       "def g(): Int = h()\ndef h(): Int = g()\n" MAIN,
       ERR_OK},
      {"direct recursion without type", "def f() = f()\n" MAIN, ERR_TYPE},
      {"mutual recursion without type",
       "def f() = g()\ndef g(): Int = f()\n" MAIN, ERR_TYPE},
      {"recursive component with an earlier completed callee",
       "def a(): Int =\n  val x = b()\n  c()\ndef b(): Int = a()\n"
       "def c() = b()\n" MAIN,
       ERR_TYPE},
      {"return without explicit type", "def f() =\n  return 1\n" MAIN,
       ERR_TYPE},
      {"return immediately from nested branch and while",
       "def f(): Double =\n  if 1 < 2 then\n    while 2 < 3 do\n"
       "      return 1\n    return 2\n  else\n    return 3\n" MAIN,
       ERR_OK},
      {"explicit return mismatch", "def f(): Int =\n  return \"bad\"\n" MAIN,
       ERR_TYPE},
      {"bare return in non-unit", "def f(): Int =\n  return\n" MAIN, ERR_TYPE},
      {"bare return in explicit unit", "@main def f(): Unit =\n  return\n",
       ERR_OK},
      {"unit discards return value", "@main def f(): Unit =\n  return 1\n",
       ERR_OK},
      {"unit discards implicit value", "@main def f(): Unit = 1\n", ERR_OK},
      {"wrong implicit return", "def f(): Int = \"bad\"\n" MAIN, ERR_TYPE},
      {"declaration has implicit unit", "def f(): Int =\n  val x = 1\n" MAIN,
       ERR_TYPE},
      {"while has implicit unit",
       "def f(): Int =\n  while 1 < 2 do\n"
       "    return 1\n" MAIN,
       ERR_TYPE},
      {"ending if must return",
       "def f(): Int =\n  if 1 < 2 then\n"
       "    return 1\n  else\n    ()\n" MAIN,
       ERR_TYPE},
      {"ending nested if returns",
       "def f(): Int =\n  if 1 < 2 then\n"
       "    if 2 < 3 then\n      return 1\n    else\n      return 2\n"
       "  else\n    return 3\n" MAIN,
       ERR_OK},
      {"ending if infers unit",
       "@main def f() =\n  if 1 < 2 then\n"
       "    ()\n  else\n    val x = 1\n",
       ERR_OK},
      {"ending if does not infer branch value",
       "def f() =\n  if 1 < 2 then\n"
       "    1\n  else\n    2\n" MAIN,
       ERR_TYPE},
      {"unreachable code still checked",
       "def f(): Int =\n  return 1\n"
       "  return \"bad\"\n" MAIN,
       ERR_TYPE},
  };

  size_t failures = 0;
  for (size_t i = 0; i < sizeof cases / sizeof *cases; ++i) {
    AstProgram program = {0};
    ErrorCode actual = analyze(cases[i].body, &program, true);
    if (actual != cases[i].expected) {
      fprintf(stderr, "%s: expected %d, got %d\n", cases[i].name,
              cases[i].expected, actual);
      ++failures;
    }
    ast_program_free(&program);
  }
  if (!check_inferred_types()) {
    fprintf(
        stderr,
        "inferred types, call names or repeat analysis failed\n"); // AI (Codex)
    ++failures;
  }
  AstProgram program = {0};
  if (analyze("@", &program, false) != ERR_LEXICAL) {
    fprintf(stderr, "a single '@' must return a lexical error\n");
    ++failures;
  }
  ast_program_free(&program);
  size_t count = sizeof cases / sizeof *cases + 2;
  printf("Semantic tests: %zu passed, %zu failed\n", count - failures,
         failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
