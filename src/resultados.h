#ifndef RESULTADOS_H
#define RESULTADOS_H

#include <stdio.h>
#include "common.h"
#include "catalogo.h"

typedef struct {
    int    tiene_filas;
    int    tiene_extremos;

    double min;
    char   fecha_min[LEN_FECHA];
    int    hora_min;

    double max;
    char   fecha_max[LEN_FECHA];
    int    hora_max;

    long   presentes;
    long   ausentes;
} ResultadoID;

// La posicion i de la tabla es el ID i.
typedef struct {
    ResultadoID    *ids;
    long            k;
    const Catalogo *cat;
} Resultados;

int  resultados_init(Resultados *r, const Catalogo *cat);
void resultados_actualizar(Resultados *r, long id, const char *fecha, int hora, double valor);
void resultados_contar_ausente(Resultados *r, long id);
void resultados_imprimir(const Resultados *r, FILE *out);
void resultados_liberar(Resultados *r);

#endif
