CC = gcc
CFLAGS = -Wall -O2

all: main

main: main.o rtree.o
	$(CC) $(CFLAGS) -o main main.o rtree.o -lm

main.o: main.c rtree.h
	$(CC) $(CFLAGS) -c main.c

rtree.o: rtree.c rtree.h
	$(CC) $(CFLAGS) -c rtree.c

clean:
	rm -f main main.o rtree.o *.csv rtree_*.bin

.PHONY: all clean