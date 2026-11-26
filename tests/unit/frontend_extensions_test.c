/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * AI (Codex), prompt: "okay, tak scanner + expr + paser + ast můžeš
 * upravovat jak chces.. zatim nesahej do semantiky a code genu"
 * Testuje konstrukce ze sekce 5 přímo přes parser_parse.
 * Překlad: cc -std=c11 -Isrc tests/unit/frontend_extensions_test.c
 *          src/ast.c src/expr.c src/parser.c src/parser_body.c
 *          src/parser_types.c src/scanner.c src/token.c -lm
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "scanner.h"

/** Doplní povinný prolog a zavolá produkční parser nad dočasným souborem.
 * Sémantika ani generátor se při tomto testu nespouštějí. */
static ErrorCode parse_source(const char *source, AstProgram *program) {
  FILE *input = tmpfile();
  if (input == NULL)
    return ERR_INTERNAL;
  fputs("import ifj26.*\n", input);
  fputs(source, input);
  rewind(input);
  Scanner scanner;
  ErrorCode error = scanner_init(&scanner, input);
  if (error == ERR_OK) {
    error = parser_parse(scanner_next, &scanner, program);
    scanner_destroy(&scanner);
  }
  fclose(input);
  return error;
}

/** Ověří strukturu výsledku. Úspěch parseru sám o sobě nezaručuje správné
 * uzly, prioritu operátorů ani zachování prázdných skupin. */
static void check_ast(void) {
  AstProgram program = {0};
  const char *source = "type Scalar = Int | String\n"
                       "case class Point(x: Int, y: Int)\n"
                       "extension (text: String)\n"
                       "  def twice: String = text + text\n"
                       "def f()(x: Scalar)(): Scalar = x\n"
                       "@main def run(): Unit =\n"
                       "  val value = f()(1)()\n"
                       "  val xs = List(1) ++ List(2) + 3\n"
                       "  val text = s\"a$$b${f()(2)()}\"\n"
                       "  val size = xs.take(1).head\n"
                       "  if true then\n    print(value)\n"
                       "  else if false then\n    print(())\n"
                       "  for i <- 1 to 4 by 2 if i != 3 do print(i)\n";
  assert(parse_source(source, &program) == ERR_OK);

  // Deklarace zůstávají v pořadí zápisu a extension vlastní své metody.
  const AstTopLevel *alias = program.declarations;
  assert(alias->kind == AST_TOP_TYPE_ALIAS);
  assert(alias->as.alias->kind == AST_TYPE_SYNTAX_UNION);
  assert(alias->as.alias->as.members.right->as.primitive == AST_TYPE_STRING);
  assert(alias->next->kind == AST_TOP_CASE_CLASS);
  const AstTopLevel *extension = alias->next->next;
  assert(extension->kind == AST_TOP_EXTENSION);
  assert(extension->as.extension.receiver->type == AST_TYPE_STRING);
  assert(extension->as.extension.methods->header.parameter_groups == NULL);

  // Hlavička i volání musí zachovat tři skupiny o velikostech 0, 1 a 0.
  const AstFunction *function = program.functions;
  const AstListGroup *groups = function->header.parameter_groups;
  assert(groups->count == 0 && groups->next->count == 1);
  assert(groups->next->next->count == 0 && groups->next->next->next == NULL);
  assert(function->header.parameters->type_syntax->kind ==
         AST_TYPE_SYNTAX_NAMED);
  const AstStatement *statement = function->next->body.statements;
  const AstExpr *call = statement->as.declaration.initializer;
  assert(call->kind == AST_EXPR_CALL && strcmp(call->as.call.name, "f") == 0);
  assert(call->as.call.argument_count == 1);
  groups = call->as.call.groups;
  assert(groups->count == 0 && groups->next->count == 1);
  assert(groups->next->next->count == 0 && groups->next->next->next == NULL);

  // Při stejné prioritě se nejprve spojí levá dvojice operandů.
  statement = statement->next;
  const AstExpr *sum = statement->as.declaration.initializer;
  assert(sum->kind == AST_EXPR_BINARY && sum->as.binary.op == AST_OP_ADD);
  const AstExpr *concat = sum->as.binary.left;
  assert(concat->kind == AST_EXPR_BINARY &&
         concat->as.binary.op == AST_OP_CONCAT);

  // Dvojice dolarů patří do textu. Volání patří do samostatné vložené části.
  statement = statement->next;
  const AstExpr *text = statement->as.declaration.initializer;
  assert(text->kind == AST_EXPR_INTERPOLATED);
  const AstInterpolationPart *part = text->as.interpolation;
  assert(part->is_text && strcmp(part->value->as.text, "a$b") == 0);
  assert(!part->next->is_text && part->next->value->kind == AST_EXPR_CALL);
  assert(part->next->next == NULL);

  // Volání take je příjemcem přístupu k členu head.
  statement = statement->next;
  const AstExpr *member = statement->as.declaration.initializer;
  assert(member->kind == AST_EXPR_MEMBER);
  assert(strcmp(member->as.member.name, "head") == 0);
  call = member->as.member.receiver;
  assert(call->kind == AST_EXPR_APPLY &&
         call->as.call.callee->kind == AST_EXPR_MEMBER);
  assert(strcmp(call->as.call.callee->as.member.name, "take") == 0);

  // Větev else obsahuje vnořené if bez vlastní větve else.
  statement = statement->next;
  assert(statement->kind == AST_STMT_IF && statement->as.conditional.has_else);
  const AstStatement *nested = statement->as.conditional.else_branch.statements;
  assert(nested->kind == AST_STMT_IF && !nested->as.conditional.has_else);

  statement = statement->next;
  assert(statement->kind == AST_STMT_FOR);
  const AstExpr *range = statement->as.for_loop.source;
  assert(range->kind == AST_EXPR_RANGE && range->as.range.inclusive);
  assert(range->as.range.step->as.integer == 2);
  assert(statement->as.for_loop.guards->expression->as.binary.op ==
         AST_OP_NOT_EQUAL);
  ast_program_free(&program);
}

/** Spustí příklady jednotlivých rozšíření i jejich kombinací a ověří,
 * že neúplné konstrukce vracejí odpovídající chybu. */
int main(void) {
  static const struct {
    const char *name;
    const char *source;
    ErrorCode expected;
  } cases[] = {
      {"FUNEXP", "@main def run(): Unit =\n  print(1 + f(g(2)))\n", ERR_OK},
      {"BOOLTHEN",
       "def invert(flag: Boolean): Boolean = !flag\n"
       "@main def run(): Unit =\n"
       "  if false then\n    print(false)\n"
       "  else if true && !false then\n    print(true)\n"
       "  print(())\n",
       ERR_OK},
      {"CONTROL",
       "@main def run(): Unit =\n"
       "  val x = if true then\n    1\n  else 0\n"
       "  for i <- 1 to x + 9 by 2 do print(i)\n"
       "  for\n    i <- 0 until x\n    if i != 3\n    if i < 8\n"
       "    if if i < 5 then\n      true\n    else\n      false\n"
       "  do\n    print(i)\n",
       ERR_OK},
      {"VALMEM", "def value(): Int = (1.25).floor.toInt\n", ERR_OK},
      {"ALGEBDT",
       "type Scalar = Int | String\n"
       "case class Point(x: Int, y: Int)\n"
       "def show(value: Scalar | Point): String =\n"
       "  value match\n"
       "    case 0 => \"zero\"\n"
       "    case n: Int if n > 0 => \"positive\"\n"
       "    case Point(x, y) => toStr(x + y)\n"
       "    case _ => \"other\"\n",
       ERR_OK},
      {"INTERPOLATEDS",
       "def show(name: String, n: Int): String =\n"
       "  s\"$name${n + 1} costs $$0, ${s\"$name\"}\"\n"
       "def lines(name: String): String = s\"\"\"First $name\nSecond\"\"\"\n",
       ERR_OK},
      {"INTERPOLATEDS + ALGEBDT",
       "def render(n: Int): Unit =\n"
       "  print(s\"\"\"${n match\n"
       "    case 0 => \"zero\"\n"
       "    case _ => \"other\"}\"\"\")\n"
       "  print(n)\n",
       ERR_OK},
      {"LAMBDAS",
       "def apply(f: (Int) => Int): Int = f(2)\n"
       "def factory(): () => Int = () =>\n  val n = 5\n  n\n"
       "@main def run(): Unit =\n"
       "  val add: (Int, Int) => Int =\n"
       "    (left: Int, right: Int) => left + right\n"
       "  val x = apply((n: Int) => n + 1)\n  print(x)\n",
       ERR_OK},
      {"LISTS",
       "@main def run(): Unit =\n"
       "  val xs: List[Int] = List.range(0, 5) ++ List(5, 6)\n"
       "  val ys = xs.take(3).tail\n"
       "  val range = (1 to 3).toList\n"
       "  for i <- ys if i > 0 do print(i)\n",
       ERR_OK},
      {"EXTKW + PARAMLISTS",
       "extension (value: Int)\n"
       "  def twice: Int = value * 2\n"
       "  def plus()(other: Int): Int = value + other\n"
       "@main def run(): Unit =\n"
       "  val x = (3).twice\n  val y = x.plus()(2)\n  print(y)\n",
       ERR_OK},
      {"PARAMLISTS",
       "def answer: Int = 42\n"
       "def offset()(value: Int): Int = value + 1\n"
       "@main def run(): Unit =\n  val x = offset()(answer)\n  print(x)\n",
       ERR_OK},
      {"inline extension and forward type",
       "extension (item: Item) def unwrap(): Int = item.n\n"
       "case class Item(n: Int)\n",
       ERR_OK},
      {"unknown type preserves base diagnostic", "def value(): Missing = 1\n",
       ERR_UNDEFINED},
      // AI (Codex), prompt "tak prosím uprav expr at to funguje podle
      // toho a oznac to jako ai generated.."
      {"comparison followed by equality", "def f(): Boolean = 1 < 2 == true\n",
       ERR_SYNTAX},
      {"equality followed by comparison",
       "def f(): Boolean = true == 1 + 2 < 4\n", ERR_SYNTAX},
      {"parentheses separate comparisons",
       "def f(): Boolean = (1 < 2) == true\n"
       "def g(): Boolean = true == (1 < 2)\n",
       ERR_OK},
      {"logical operators separate comparisons",
       "def f(): Boolean = 1 < 2 && 3 == 4 || 5 >= 6\n", ERR_OK},
      {"if expression requires else",
       "@main def run(): Unit =\n  val x = if true then 1\n", ERR_SYNTAX},
      {"argument list still rejects same-line trailing comma",
       "@main def run(): Unit =\n  print(f(1,))\n", ERR_SYNTAX},
      {"interpolation requires closing brace",
       "def f(): String = s\"${1 + 2\"\n", ERR_LEXICAL},
  };

  unsigned failures = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    AstProgram program = {0};
    ErrorCode actual = parse_source(cases[i].source, &program);
    if (actual != cases[i].expected) {
      fprintf(stderr, "%s: expected %d, got %d\n", cases[i].name,
              cases[i].expected, actual);
      ++failures;
    }
    ast_program_free(&program);
  }
  if (failures == 0) {
    check_ast();
    puts("IFJ26 frontend extensions: OK");
  }
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
