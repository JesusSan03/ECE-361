# Makefile for the program, tests, and memory checks.
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -g
SANFLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer
LDLIBS = -lm
SOURCES = main.c sensor.c fsm.c store.c aux.c report.c status.c scenario.c calendar.c
TEST_SOURCES = tests/test_project.c sensor.c fsm.c store.c aux.c report.c status.c scenario.c calendar.c
MODEL = iom361_r4.c

.PHONY: all test clean test-sanitize
all: irrigation

irrigation: $(SOURCES) $(MODEL)
	$(CC) $(CFLAGS) -I. $^ -o $@ $(LDLIBS)

unit_tests: $(TEST_SOURCES) $(MODEL)
	$(CC) $(CFLAGS) -I. $^ -o $@ $(LDLIBS)

test: irrigation unit_tests
	sh tests/run_all.sh

test-sanitize:
	$(MAKE) clean
	$(MAKE) CFLAGS='$(CFLAGS) $(SANFLAGS)' test

clean:
	rm -f irrigation unit_tests *.o scenarios/*.actual tests/.bad_scenario.tmp
	rm -rf irrigation.dSYM unit_tests.dSYM
