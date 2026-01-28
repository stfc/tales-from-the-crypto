CC=gcc
CFLAGS=-ggdb -Wall
LDLIBS=-lz -lreadline

timber:	timber.o main.o

%.o: %.c
	gcc -c -o $@ $(CFLAGS) $<
