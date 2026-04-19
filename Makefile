CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -O2
LDFLAGS ?=

SRC     = chash.c
OBJ     = $(SRC:.c=.o)

.PHONY: all test clean

all: chash_demo test_chash

chash_demo: main.o $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

test_chash: tests/test_chash.o $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c chash.h
	$(CC) $(CFLAGS) -c -o $@ $<

tests/test_chash.o: tests/test_chash.c chash.h
	$(CC) $(CFLAGS) -c -o $@ $<

test: test_chash
	./test_chash

clean:
	rm -f *.o tests/*.o chash_demo test_chash
