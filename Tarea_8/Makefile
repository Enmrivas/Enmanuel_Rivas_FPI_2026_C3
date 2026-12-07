ifeq ($(OS),Windows_NT)
EXEEXT := .exe
RUN := biblioteca.exe
RM := del /Q
else
EXEEXT :=
RUN := ./biblioteca
RM := rm -f
endif

CC = gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2 -g
CPPFLAGS ?= -Isrc

TARGET := biblioteca$(EXEEXT)
TEST_TARGET := tests/test_core$(EXEEXT)

SRC := src/main.c src/util.c src/dates.c src/db.c src/json.c src/ui.c src/screens.c
TEST_SRC := tests/test_core.c src/util.c src/dates.c src/db.c src/json.c

.PHONY: all run test clean analyze

all: $(TARGET)

$(TARGET): $(SRC) $(wildcard src/*.h)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $(SRC)

run: $(TARGET)
	$(RUN)

$(TEST_TARGET): $(TEST_SRC) $(wildcard src/*.h)
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $(TEST_SRC)

test: $(TEST_TARGET)
	$(TEST_TARGET)

analyze:
	$(CC) $(CFLAGS) -fanalyzer $(CPPFLAGS) -fsyntax-only $(SRC)

clean:
ifeq ($(OS),Windows_NT)
	-$(RM) biblioteca.exe
	-$(RM) tests\\test_core.exe
	-$(RM) src\\*.o
	-$(RM) tests\\*.o
else
	-rm -f biblioteca tests/test_core src/*.o tests/*.o
endif
