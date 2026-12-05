CC = gcc
CFLAGS = -Wall -Wextra -std=c17 -g -D_DEFAULT_SOURCE
FUENTES = main.c disco.c contigua.c enlazada.c indexada.c

simulador: $(FUENTES) disco.h
	$(CC) $(CFLAGS) $(FUENTES) -o simulador

clean:
	rm -rf simulador simulador.dSYM

.PHONY: clean
