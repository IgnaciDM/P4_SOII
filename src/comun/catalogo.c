#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "catalogo.h"
#include "common.h"
#include "parser.h"

enum { CAMPOS_CATALOGO = 6 };

static int cabecera_valida(char *campos[])
{
    static const char *const nombres[CAMPOS_CATALOGO] = {
        "ID", "CODI_EOI", "ESTACION", "MAGNITUD", "CONTAMINANTE", "UNIDAD"
    };

    for (int i = 0; i < CAMPOS_CATALOGO; i++) {
        if (strcmp(campos[i], nombres[i]) != 0) {
            return 0;
        }
    }
    return 1;
}

static int ampliar_catalogo(Catalogo *cat, size_t *capacidad)
{
    // Comprueba si duplicar la capacidad actual superaría el límite máximo de memoria direccionable 
    if (*capacidad > SIZE_MAX / sizeof *cat->entradas / 2) {
        return 1;
    }

    //Si se acaba de crear cap==0 asignamos 16 entradas de lo contrario multiplicamos su capacidad por 2
    size_t nueva_capacidad = *capacidad == 0 ? 16 : *capacidad * 2;
    EntradaCatalogo *entradas = realloc(cat->entradas, nueva_capacidad * sizeof *entradas);
    if (entradas == NULL) {
        return 1;
    }

    cat->entradas = entradas;
    *capacidad = nueva_capacidad;
    return 0;
}

static int comparar_ids(const void *a, const void *b)
{
    const EntradaCatalogo *primera = a;
    const EntradaCatalogo *segunda = b;
    return (primera->id > segunda->id) - (primera->id < segunda->id);
}

static int catalogo_leer(FILE *f, const char *ruta, Catalogo *cat)
{
    char linea[L_LINEA];
    size_t num_linea = 0;
    size_t capacidad = 0;

    while (fgets(linea, sizeof linea, f) != NULL) {
        num_linea++;
        if (strchr(linea, '\n') == NULL && fgetc(f) != EOF) {
            fprintf(stderr, "%s:%zu: linea demasiado larga\n", ruta, num_linea);
            return 1;
        }

        char *campos[CAMPOS_CATALOGO];
        if (strpbrk(linea, "\"\t") != NULL ||
            split_fields(linea, campos, CAMPOS_CATALOGO) != CAMPOS_CATALOGO) {
            fprintf(stderr, "%s:%zu: se esperaban seis campos CSV sin comillas ni tabuladores\n",ruta, num_linea);
            return 1;
        }

        if (num_linea == 1) {
            if (!cabecera_valida(campos)) {
                fprintf(stderr, "%s:1: cabecera del catalogo no valida\n", ruta);
                return 1;
            }
            continue;
        }

        long id;
        long magnitud;
        if (parse_id(campos[0], &id) != 0 || id < 0 ||
            parse_id(campos[3], &magnitud) != 0 || magnitud < INT_MIN || magnitud > INT_MAX) {
            fprintf(stderr, "%s:%zu: ID o MAGNITUD no valido\n", ruta, num_linea);
            return 1;
        }

        if (cat->k == LONG_MAX ||
            ((size_t)cat->k == capacidad && ampliar_catalogo(cat, &capacidad) != 0)) {
            fprintf(stderr, "%s:%zu: no hay memoria para el catalogo\n", ruta, num_linea);
            return 1;
        }

        /* Las comas ya son terminadores nulos. Se conserva todo en un bloque. */

        //calculamos la longitud de todo el bloque en bytes +1 caracter nulo \0 final
        size_t longitud = (size_t)(campos[5] - campos[1]) + strlen(campos[5]) + 1;
        char *texto = malloc(longitud);
        if (texto == NULL) {
            fprintf(stderr, "%s:%zu: no hay memoria para el catalogo\n", ruta, num_linea);
            return 1;
        }
        memcpy(texto, campos[1], longitud); //Copia de golpe todos los bytes desde el inicio de campos[1] hasta el \0 final de campos[5]
        //usamos memcpy porque cada campo esta separado por \0 por tanto strcpy se pararia en el primer campo 

        cat->entradas[cat->k++] = (EntradaCatalogo){
            .id = id,
            .codi_eoi = texto,
            .estacion = texto + (campos[2] - campos[1]),
            .magnitud = (int)magnitud,
            .contaminante = texto + (campos[4] - campos[1]),
            .unidad = texto + (campos[5] - campos[1]),
            .texto = texto
        };
    }

    if (ferror(f)) {
        fprintf(stderr, "%s:%zu: error al leer el catalogo\n", ruta, num_linea + 1);
        return 1;
    }
    if (num_linea == 0) {
        fprintf(stderr, "%s:1: falta la cabecera del catalogo\n", ruta);
        return 1;
    }

    if (cat->k > 1) {
        qsort(cat->entradas, (size_t)cat->k, sizeof *cat->entradas, comparar_ids);
    }

    //id=1 pos=1 | id=2 pos 2 ....
    for (long i = 0; i < cat->k; i++) {
        if (cat->entradas[i].id != i) {
            fprintf(stderr, "%s: los IDs deben ser unicos y consecutivos desde 0\n", ruta);
            return 1;
        }
    }

    return 0;
}

int catalogo_cargar(const char *ruta, Catalogo *cat)
{
    *cat = (Catalogo){0};
    FILE *f = fopen(ruta, "rb");
    if (f == NULL) {
        perror(ruta);
        return 1;
    }

    int fallo = catalogo_leer(f, ruta, cat);
    fclose(f);
    if (fallo) {
        catalogo_liberar(cat);
    }
    return fallo;
}

int catalogo_contiene(const Catalogo *cat, long id)
{  
    return id >= 0 && id < cat->k;
}

void catalogo_liberar(Catalogo *cat)
{
    for (long i = 0; i < cat->k; i++) {
        free(cat->entradas[i].texto);
    }
    free(cat->entradas);
    *cat = (Catalogo){0};
}
