CC = gcc
CFLAGS = -g -std=c99 -Wall -Werror


compare: compare.o
	$(CC) $(CFLAGS) $^ -o $@ -lm


compare.o: compare.c
	$(CC) $(CFLAGS) -c $< -o $@



# compiles everything at once
all: compare


.PHONY: clean

clean: # for recompiling purposes
	rm -f compare compare.o