CC=gcc
CFLAGS=-Wall -Wextra -std=c11

UNAME_S := $(shell uname -s)
ifeq ($(OS),Windows_NT)
    LIBS=-lws2_32
    EXT=.exe
else
    LIBS=
    EXT=
endif

all: sip_servidor$(EXT) sip_cliente$(EXT)

sip_servidor$(EXT): src/sip_servidor.c src/sip_common.h
	$(CC) -o $@ src/sip_servidor.c $(CFLAGS) $(LIBS)

sip_cliente$(EXT): src/sip_cliente.c src/sip_common.h
	$(CC) -o $@ src/sip_cliente.c $(CFLAGS) $(LIBS)

clean:
	rm -f sip_servidor sip_cliente sip_servidor.exe sip_cliente.exe
