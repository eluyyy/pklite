CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra

all: pklog

pklog: pklog.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f pklog

.PHONY: all clean
