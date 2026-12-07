.SUFFIXES:

CC      ?= gcc
FLEX    ?= flex
BISON   ?= bison
CFLAGS  ?= -std=gnu11 -Wall -Wextra -Wpedantic -g
JASMIN  ?= jasmin
TARGET  := upl_compiler
all: $(TARGET)

# Generate the parser once; the header is produced by the same Bison command.
BTL1.tab.c: BTL1.y BTL1.h semantic.h tac.h jasmin.h optimize.h diag.h
	$(BISON) -Wall -d -o $@ BTL1.y

BTL1.tab.h: BTL1.tab.c
	@test -f $@

lex.yy.c: BTL1.l BTL1.tab.h BTL1.h
	$(FLEX) -o $@ BTL1.l

$(TARGET): BTL1.c semantic.c tac.c optimize.c jasmin.c diag.c BTL1.h semantic.h tac.h optimize.h jasmin.h diag.h lex.yy.c BTL1.tab.c
	$(CC) $(CFLAGS) -o $@ BTL1.c semantic.c tac.c optimize.c jasmin.c diag.c lex.yy.c BTL1.tab.c

semantic_test: BTL1.c semantic.c diag.c tests/semantic/test_semantic.c BTL1.h semantic.h diag.h
	$(CC) $(CFLAGS) -I. -o $@ BTL1.c semantic.c diag.c tests/semantic/test_semantic.c

check-semantic: semantic_test
	./semantic_test

tac_test: BTL1.c tac.c optimize.c diag.c tests/tac/test_tac.c BTL1.h tac.h optimize.h diag.h
	$(CC) $(CFLAGS) -I. -o $@ BTL1.c tac.c optimize.c diag.c tests/tac/test_tac.c

check-tac: tac_test
	./tac_test

jasmin_test: BTL1.c tac.c optimize.c jasmin.c diag.c tests/jasmin/test_jasmin.c BTL1.h tac.h optimize.h jasmin.h diag.h
	$(CC) $(CFLAGS) -I. -o $@ BTL1.c tac.c optimize.c jasmin.c diag.c tests/jasmin/test_jasmin.c

check-jasmin: jasmin_test
	./jasmin_test

# Assemble the generated Jasmin file. Run after ./upl_compiler source.upl.
assemble: $(TARGET)
	@test -n "$(SOURCE)" || (echo "Usage: make assemble SOURCE=program.upl"; exit 1)
	$(JASMIN) -d $(dir $(SOURCE)) $(basename $(SOURCE)).j

# Full test suite: Requirements 1-3 backend unit tests; integration requires Flex/Bison.
test: $(TARGET) check-semantic check-tac check-jasmin
	bash tests/run_compiler_tests.sh ./$(TARGET)

clean:
	rm -f $(TARGET) semantic_test tac_test jasmin_test lex.yy.c BTL1.tab.c BTL1.tab.h

.PHONY: all clean check-semantic check-tac check-jasmin assemble test
