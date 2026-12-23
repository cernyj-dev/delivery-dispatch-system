CC = gcc
CFLAGS = -Wall -Wextra -g
PROGRAMS = central estafeta gerador tarifador

all: $(PROGRAMS)

central: src/central.c src/central.h src/common.h
	$(CC) $(CFLAGS) -pthread src/central.c -o $@

estafeta: src/estafeta.c src/estafeta.h src/common.h
	$(CC) $(CFLAGS) -pthread src/estafeta.c -o $@

gerador: src/gerador.c src/gerador.h src/common.h
	$(CC) $(CFLAGS) src/gerador.c -o $@

tarifador: src/tarifador.c
	$(CC) $(CFLAGS) src/tarifador.c -o $@

test: all
	./tests/run_tests.sh

clean:
	rm -f $(PROGRAMS) central.lock /tmp/estafeta_*

.PHONY: all test clean
