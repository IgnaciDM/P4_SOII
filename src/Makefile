CC = gcc
CPPFLAGS += -Icomun
CFLAGS = -Wall -Wextra -O2 -std=gnu11
COMUN = comun/catalogo.c comun/parser.c comun/resultados.c comun/medidas.c
PARTE1 = parte1_secuencial
PARTE2 = parte2_concurrente
CONCURRENTE = $(PARTE2)/concurrente.c $(COMUN)

.PHONY: all debug clean

all:
	$(CC) $(CPPFLAGS) $(CFLAGS) $(PARTE1)/secuencial.c $(COMUN) -o secuencial
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread $(PARTE2)/paralelo.c $(CONCURRENTE) -o paralelo
	$(CC) $(CPPFLAGS) $(CFLAGS) -pthread $(PARTE2)/prodcons.c $(CONCURRENTE) -o prodcons

debug: CFLAGS += -g
debug: all

clean:
	rm -f secuencial paralelo prodcons *.o comun/*.o $(PARTE1)/*.o $(PARTE2)/*.o
