#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "catalogo.h"
#include "resultados.h"

int resultados_init(Resultados *r, const Catalogo *cat){
    /*Esta función inicializa la estructura Resultados
     reservando memoria para un arreglo paralelo al catálogo (r->ids)
     y poniendo todos sus contadores y métricas a cero.*/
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

// Las fechas "AAAA-MM-DD" se pueden comparar como texto con strcmp.
static int es_anterior(const char *fecha, int hora, const char *fecha_ref, int hora_ref)
{
    int cmp = strcmp(fecha, fecha_ref);

    if (cmp < 0) {
        return 1;
    }
    if (cmp == 0 && hora < hora_ref) {
        return 1;
    }
    return 0;
}

void resultados_actualizar(Resultados *r, long id, const char *fecha, int hora, double valor)
{
    if (id < 0 || id >= r->k) {
        return;
    }

    ResultadoID *res = &r->ids[id];

    res->tiene_filas = 1;
    res->presentes++;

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

    // En caso de empate gana la fecha y hora mas antigua.
    if (valor < res->min ||
        (valor == res->min && es_anterior(fecha, hora, res->fecha_min, res->hora_min))) {
        res->min = valor;
        strcpy(res->fecha_min, fecha);
        res->hora_min = hora;
    }

    if (valor > res->max ||
        (valor == res->max && es_anterior(fecha, hora, res->fecha_max, res->hora_max))) {
        res->max = valor;
        strcpy(res->fecha_max, fecha);
        res->hora_max = hora;
    }
}

void resultados_contar_ausente(Resultados *r, long id)
{
    if (id < 0 || id >= r->k) {
        return;
    }

    r->ids[id].tiene_filas = 1;
    r->ids[id].ausentes++;
}

void resultados_imprimir(const Resultados *r, FILE *out)
{
    fprintf(out, "ID\tCODI_EOI\tMAGNITUD\tUNIDAD\tMIN\tFECHA_MIN\tHORA_MIN\t"
                 "MAX\tFECHA_MAX\tHORA_MAX\tPRESENTES\tAUSENTES\n");

    for (long i = 0; i < r->k; i++) {
        const ResultadoID *res = &r->ids[i];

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
            fprintf(out, "NA\tNA\tNA\tNA\tNA\tNA\t");
        }

        fprintf(out, "%ld\t%ld\n", res->presentes, res->ausentes);
    }
}

void resultados_liberar(Resultados *r)
{
    free(r->ids);
    r->ids = NULL;
    r->k = 0;
    r->cat = NULL;
}
