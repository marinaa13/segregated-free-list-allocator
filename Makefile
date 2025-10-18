CC=gcc
CFLAGS=-Wall -Wextra -std=c99

TARGETS = sfl

build: $(TARGETS)

sfl: sfl.c
	$(CC) $(CFLAGS) sfl.c -lm -o sfl

pack:
	zip -FSr 311CA_SimionMarina_Tema1.zip README Makefile *.c *.h

clean:
	rm -f $(TARGETS)

.PHONY: pack clean