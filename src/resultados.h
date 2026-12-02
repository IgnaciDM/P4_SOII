/* resultados.h - Estadisticas por ID (minimo, maximo, presentes, ausentes). */
#ifndef RESULTADOS_H
#define RESULTADOS_H

#include <stdio.h>
#include "common.h"
#include "catalogo.h"

/* Resultados de un solo ID del catalogo. */
typedef struct {
    int    tiene_filas;              /* 1 si el ID aparece en alguna fila del fichero */
    int    tiene_extremos;           /* 1 si ya se ha procesado alguna medida presente */

    double min;                      /* valor minimo */
    char   fecha_min[LEN_FECHA];     /* fecha del minimo ("AAAA-MM-DD") */
    int    hora_min;                 /* hora del minimo (1 a 24) */

    double max;                      /* valor maximo */
    char   fecha_max[LEN_FECHA];     /* fecha del maximo */
    int    hora_max;                 /* hora del maximo */

    long   presentes;                /* numero de medidas presentes */
    long   ausentes;                 /* numero de medidas ausentes */
} ResultadoID;

/* Resultados de todos los IDs: la posicion i de la tabla es el ID i. */
typedef struct {
    ResultadoID    *ids;             /* tabla con k posiciones */
    long            k;               /* numero de IDs del catalogo */
    const Catalogo *cat;             /* catalogo, para imprimir CODI_EOI, MAGNITUD y UNIDAD */
} Resultados;

int  resultados_init(Resultados *r, const Catalogo *cat);
void resultados_actualizar(Resultados *r, long id, const char *fecha, int hora, double valor);
void resultados_contar_ausente(Resultados *r, long id);
void resultados_imprimir(const Resultados *r, FILE *out);
void resultados_liberar(Resultados *r);

#endif /* RESULTADOS_H */