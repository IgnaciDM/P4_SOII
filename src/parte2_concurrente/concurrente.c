#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include "concurrente.h"

int entero_positivo(const char *texto, size_t *valor)
{
    const char *digitos = texto + (*texto == '+');
    if (*digitos < '0' || *digitos > '9') {
        return 0;
    }

    char *fin;
    errno = 0;
    uintmax_t numero = strtoumax(digitos, &fin, 10);
    if (*fin != '\0' || errno == ERANGE || numero == 0 || numero > SIZE_MAX) {
        return 0;
    }
    *valor = (size_t)numero;
    return 1;
}

void error_pthread(const char *operacion, int error)
{
    fprintf(stderr, "%s: %s\n", operacion, strerror(error));
}

void hilo_esperar(pthread_t hilo)
{
    int error = pthread_join(hilo, NULL);
    if (error != 0) {
        error_pthread("pthread_join", error);
        exit(EXIT_FAILURE);
    }
}

int bloque_init(Bloque *bloque, size_t capacidad)
{
    if (capacidad > SIZE_MAX / sizeof *bloque->lineas) {
        fprintf(stderr, "El bloque de medidas es demasiado grande\n");
        return 1;
    }

    bloque->nelems = 0;
    bloque->lineas = malloc(capacidad * sizeof *bloque->lineas);
    if (bloque->lineas == NULL) {
        perror("Reserva del bloque de medidas");
        return 1;
    }
    return 0;
}

void bloque_leer(Bloque *bloque, FILE *archivo, size_t capacidad)
{
    bloque->nelems = 0;
    if (ferror(archivo)) {
        return;
    }

    while (bloque->nelems < capacidad &&
           fgets(bloque->lineas[bloque->nelems], L_LINEA, archivo) != NULL) {
        bloque->nelems++;
    }
}

void bloque_liberar(Bloque *bloque)
{
    free(bloque->lineas);
}

int compartidos_init(ResultadosCompartidos *compartidos, const Catalogo *cat)
{
    if (resultados_init(&compartidos->datos, cat)) {
        return 1;
    }

    int error = pthread_mutex_init(&compartidos->mutex, NULL);
    if (error != 0) {
        error_pthread("Mutex de resultados", error);
        resultados_liberar(&compartidos->datos);
        return 1;
    }
    return 0;
}

/* El hilo principal imprime y libera los resultados después de todos los join. */
void compartidos_imprimir(const ResultadosCompartidos *compartidos)
{
    resultados_imprimir(&compartidos->datos, stdout);
}

void compartidos_liberar(ResultadosCompartidos *compartidos)
{
    pthread_mutex_destroy(&compartidos->mutex);
    resultados_liberar(&compartidos->datos);
}

int bloque_procesar(Bloque *bloque, const Catalogo *cat, ResultadosCompartidos *compartidos)
{
    for (size_t i = 0; i < bloque->nelems; i++) {
        Medida medida;
        const char *error = medida_analizar(bloque->lineas[i], cat, &medida);
        if (error != NULL) {
            fprintf(stderr, "Fila de medidas: %s\n", error);
            return 1;
        }

        /* Las 24 actualizaciones de la fila comparten una sección crítica. */
        pthread_mutex_lock(&compartidos->mutex);
        medida_aplicar(&medida, &compartidos->datos);
        pthread_mutex_unlock(&compartidos->mutex);
    }
    return 0;
}
