CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -g
.PHONY: all test memcheck clean
all: test_ht

test_ht: ht.c ht.h tests/test_ht.c
	$(CC) $(CFLAGS) -I. ht.c tests/test_ht.c -o test_ht

test: test_ht
	./test_ht

memcheck:
	$(CC) $(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer -I. ht.c tests/test_ht.c -o test_ht_sanitize
	./test_ht_sanitize

clean:
	rm -f test_ht test_ht_sanitize
