.PHONY: all debug clean

all:
	gcc -Wall -Wextra -O2 -std=gnu11 secuencial.c catalogo.c parser.c resultados.c -o secuencial

debug:
	gcc -Wall -Wextra -O2 -std=gnu11 -g secuencial.c catalogo.c parser.c resultados.c -o secuencial

clean:
	rm -f secuencial *.o
