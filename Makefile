CFLAGS=-std=gnu99 -Wall -Wextra -Werror -pedantic -pthread

.PHONY: all clean pack
all: proj2

proj2: proj2.c proj2.h
	gcc $(CFLAGS) $^ -o proj2

clean:
	rm proj2
pack:
	zip proj2.zip Makefile *.c *.h