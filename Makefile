CC ?= gcc
CFLAGS = -O2 -Wall -Wextra -Werror

all: bench guess

bench: bench.c naive.c ct.c compare.h
	$(CC) $(CFLAGS) naive.c ct.c bench.c -o bench

guess: guess.c naive.c compare.h
	$(CC) $(CFLAGS) naive.c guess.c -o guess

asm: naive.c ct.c
	$(CC) -O0 -S naive.c -o naive_O0.s && $(CC) -O3 -S ct.c -o ct_O3.s
