#ifndef CONCURRENTE_H
#define CONCURRENTE_H

#include <pthread.h>
#include "medidas.h"

typedef struct {
    size_t nelems;
    char (*lineas)[L_LINEA];
} Bloque;

typedef struct {
    pthread_mutex_t mutex;
    Resultados datos;
} ResultadosCompartidos;

int entero_positivo(const char *texto, size_t *valor);
void error_pthread(const char *operacion, int error);
void hilo_esperar(pthread_t hilo);

int bloque_init(Bloque *bloque, size_t capacidad);
void bloque_leer(Bloque *bloque, FILE *archivo, size_t capacidad);
void bloque_liberar(Bloque *bloque);

int compartidos_init(ResultadosCompartidos *compartidos, const Catalogo *cat);
void compartidos_imprimir(const ResultadosCompartidos *compartidos);
void compartidos_liberar(ResultadosCompartidos *compartidos);
int bloque_procesar(Bloque *bloque, const Catalogo *cat, ResultadosCompartidos *compartidos);

#endif
