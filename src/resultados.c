/* resultados.c - Guarda y actualiza las estadisticas de cada ID. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "catalogo.h"
#include "resultados.h"

/* Reserva una posicion por cada ID del catalogo y la deja vacia.
   Devuelve 0 si todo va bien y 1 si no hay memoria. */
int resultados_init(Resultados *r, const Catalogo *cat)
{
    r->k = cat->k;
    r->cat = cat;

    r->ids = malloc(r->k * sizeof(ResultadoID));
    if (r->ids == NULL && r->k > 0) {
        fprintf(stderr, "Error: no hay memoria para los resultados\n");
        return 1;
    }

    for (long i = 0; i < r->k; i++) {
        r->ids[i].tiene_filas = 0;
        r->ids[i].tiene_extremos = 0;

        r->ids[i].min = 0.0;
        r->ids[i].fecha_min[0] = '\0';
        r->ids[i].hora_min = 0;

        r->ids[i].max = 0.0;
        r->ids[i].fecha_max[0] = '\0';
        r->ids[i].hora_max = 0;

        r->ids[i].presentes = 0;
        r->ids[i].ausentes = 0;
    }

    return 0;
}

/* Devuelve 1 si (fecha, hora) es anterior a (fecha_ref, hora_ref).
   Las fechas "AAAA-MM-DD" se pueden comparar como texto con strcmp. */
static int es_anterior(const char *fecha, int hora, const char *fecha_ref, int hora_ref)
{
    int cmp = strcmp(fecha, fecha_ref);

    if (cmp < 0) {
        return 1;               /* fecha mas antigua */
    }
    if (cmp == 0 && hora < hora_ref) {
        return 1;               /* misma fecha y hora menor */
    }
    return 0;
}

/* Anota una medida presente del ID: suma un presente y actualiza minimo y maximo.
   En caso de empate gana la fecha mas antigua y, con la misma fecha, la hora menor. */
void resultados_actualizar(Resultados *r, long id, const char *fecha, int hora, double valor)
{
    if (id < 0 || id >= r->k) {
        return;                 /* ID fuera de la tabla: no se toca nada */
    }

    ResultadoID *res = &r->ids[id];

    res->tiene_filas = 1;
    res->presentes++;

    /* Primera medida presente: es a la vez el minimo y el maximo. */
    if (res->tiene_extremos == 0) {
        res->min = valor;
        strcpy(res->fecha_min, fecha);
        res->hora_min = hora;

        res->max = valor;
        strcpy(res->fecha_max, fecha);
        res->hora_max = hora;

        res->tiene_extremos = 1;
        return;
    }

    /* Minimo: valor menor, o mismo valor con fecha/hora anterior. */
    if (valor < res->min ||
        (valor == res->min && es_anterior(fecha, hora, res->fecha_min, res->hora_min))) {
        res->min = valor;
        strcpy(res->fecha_min, fecha);
        res->hora_min = hora;
    }

    /* Maximo: valor mayor, o mismo valor con fecha/hora anterior. */
    if (valor > res->max ||
        (valor == res->max && es_anterior(fecha, hora, res->fecha_max, res->hora_max))) {
        res->max = valor;
        strcpy(res->fecha_max, fecha);
        res->hora_max = hora;
    }
}

/* Anota una medida ausente (campo horario vacio) del ID. */
void resultados_contar_ausente(Resultados *r, long id)
{
    if (id < 0 || id >= r->k) {
        return;
    }

    r->ids[id].tiene_filas = 1;
    r->ids[id].ausentes++;
}

/* Escribe la tabla TSV: cabecera y una fila por cada ID con alguna fila, ordenada por ID. */
void resultados_imprimir(const Resultados *r, FILE *out)
{
    fprintf(out, "ID\tCODI_EOI\tMAGNITUD\tUNIDAD\tMIN\tFECHA_MIN\tHORA_MIN\t"
                 "MAX\tFECHA_MAX\tHORA_MAX\tPRESENTES\tAUSENTES\n");

    for (long i = 0; i < r->k; i++) {
        const ResultadoID *res = &r->ids[i];

        /* Un ID sin filas en el fichero de medidas no se imprime. */
        if (res->tiene_filas == 0) {
            continue;
        }

        fprintf(out, "%ld\t%s\t%d\t%s\t", i,
                r->cat->entradas[i].codi_eoi,
                r->cat->entradas[i].magnitud,
                r->cat->entradas[i].unidad);

        if (res->tiene_extremos == 1) {
            fprintf(out, "%.3f\t%s\t%02d\t%.3f\t%s\t%02d\t",
                    res->min, res->fecha_min, res->hora_min,
                    res->max, res->fecha_max, res->hora_max);
        } else {
            /* Solo ausencias: NA en minimo, maximo, fechas y horas. */
            fprintf(out, "NA\tNA\tNA\tNA\tNA\tNA\t");
        }

        fprintf(out, "%ld\t%ld\n", res->presentes, res->ausentes);
    }
}

/* Libera la memoria reservada en resultados_init. */
void resultados_liberar(Resultados *r)
{
    free(r->ids);
    r->ids = NULL;
    r->k = 0;
    r->cat = NULL;
}