CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Wpedantic

all: vsa64fix

vsa64fix: vsa64fix.c
	$(CC) $(CFLAGS) -o $@ $<

win98:
	wcl386 -q -bt=nt -w4 -we -oneatx vsa64fix.c

.PHONY: all win98
