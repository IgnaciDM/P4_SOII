#ifndef MEDIDAS_H
#define MEDIDAS_H

#include "resultados.h"

typedef struct {
    long id;
    const char *fecha; /* Apunta a la línea analizada. */
    double valores[NUM_HORAS];
    int presentes[NUM_HORAS];
} Medida;

/* Abre el fichero de medidas y descarta la cabecera. */
FILE *medidas_abrir(const char *ruta);

/* Devuelve NULL o el diagnóstico de la primera infracción. */
const char *medida_analizar(char *linea, const Catalogo *cat, Medida *medida);
void medida_aplicar(const Medida *medida, Resultados *resultados);

#endif
