CC ?= gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Werror

.PHONY: all asm clean

all: bench guess

bench: bench.c naive.c ct.c compare.h
	$(CC) $(CFLAGS) naive.c ct.c bench.c -o bench

guess: guess.c naive.c compare.h
	$(CC) $(CFLAGS) naive.c guess.c -o guess

asm: naive.c ct.c
	$(CC) -std=c11 -O0 -S naive.c -o naive_O0.s && $(CC) -std=c11 -O3 -S ct.c -o ct_O3.s

clean:
	rm -f bench guess naive_O0.s ct_O3.s *.o *.so
