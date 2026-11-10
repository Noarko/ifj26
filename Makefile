# Projekt: Implementace překladače imperativního jazyka IFJ26
# Autoři: TODO jméno (xlogin00), ...
# Kostra vygenerována AI (Claude), prompt: "priprav kostru repozitára pre projekt IFJ26 (Makefile s cieľmi build/check/build-check)"

CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -pedantic -O2
LDFLAGS ?=
LDLIBS  ?= -lm

TARGET  := ifj26
SRCDIR  := src
SRCS    := $(wildcard $(SRCDIR)/*.c)
OBJS    := $(SRCS:.c=.o)
HDRS    := $(wildcard $(SRCDIR)/*.h)

# Default target: only compile (this is what the graders run).
.PHONY: build
build: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(SRCDIR)/%.o: $(SRCDIR)/%.c $(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

# Static checks (tools may be missing on Merlin, so never part of `build`).
.PHONY: check format-check format
check: format-check
	@command -v cppcheck >/dev/null && cppcheck --quiet --enable=warning,style,performance,portability --std=c11 --error-exitcode=1 $(SRCDIR) || echo "cppcheck not available, skipping"

format-check:
	clang-format --dry-run --Werror $(SRCS) $(HDRS)

format:
	clang-format -i $(SRCS) $(HDRS)

.PHONY: build-check
build-check: check build

# Debug build with sanitizers (use during development).
.PHONY: debug
debug: CFLAGS := -std=c11 -Wall -Wextra -pedantic -g -O0 -fsanitize=address,undefined
debug: LDFLAGS := -fsanitize=address,undefined
debug: clean $(TARGET)

.PHONY: test
test: $(TARGET)
	./tests/run_tests.sh

.PHONY: test-parser
test-parser:
	mkdir -p tmp
	$(CC) $(CFLAGS) -Isrc tests/unit/parser_prefix_test.c src/parser.c src/ast.c $(LDFLAGS) -o tmp/parser_prefix_test
	./tmp/parser_prefix_test

# Submission archive (run tools/is_it_ok.sh on the result).
PACK := xlogin00.zip
.PHONY: pack
pack: clean
	rm -f $(PACK)
	zip -r $(PACK) Makefile rozdeleni rozsireni dokumentace.pdf $(SRCDIR)

.PHONY: clean
clean:
	rm -f $(TARGET) $(SRCDIR)/*.o
