#include <stdlib.h>
#include "concurrente.h"

typedef struct {
    FILE *archivo;
    size_t filas_por_bloque;
    pthread_mutex_t mutex;
} Lector;

typedef struct {
    pthread_t hilo;
    Lector *lector;
    const Catalogo *cat;
    ResultadosCompartidos *resultados;
    Bloque bloque;
    int fallo;
} Trabajador;

static void lector_tomar(Lector *lector, Bloque *bloque)
{
    pthread_mutex_lock(&lector->mutex);
    bloque_leer(bloque, lector->archivo, lector->filas_por_bloque);
    pthread_mutex_unlock(&lector->mutex);
}

static void *trabajar(void *argumento)
{
    Trabajador *trabajador = argumento;
    for (;;) {
        lector_tomar(trabajador->lector, &trabajador->bloque);
        if (trabajador->bloque.nelems == 0) {
            return NULL;
        }
        trabajador->fallo |= bloque_procesar(&trabajador->bloque, trabajador->cat,
                                             trabajador->resultados);
    }
}

static int ejecutar(FILE *archivo, const Catalogo *cat, ResultadosCompartidos *resultados,
                    size_t hilos, size_t filas_por_bloque)
{
    Trabajador *trabajadores = calloc(hilos, sizeof *trabajadores);
    if (trabajadores == NULL) {
        perror("Reserva de trabajadores");
        return 1;
    }

    Lector lector = {.archivo = archivo, .filas_por_bloque = filas_por_bloque};
    int error = pthread_mutex_init(&lector.mutex, NULL);
    if (error != 0) {
        error_pthread("Mutex de lectura", error);
        free(trabajadores);
        return 1;
    }

    size_t activos = 0;
    for (; activos < hilos; activos++) {
        Trabajador *trabajador = &trabajadores[activos];
        trabajador->lector = &lector;
        trabajador->cat = cat;
        trabajador->resultados = resultados;
        if (bloque_init(&trabajador->bloque, filas_por_bloque)) {
            break;
        }
        error = pthread_create(&trabajador->hilo, NULL, trabajar, trabajador);
        if (error != 0) {
            error_pthread("Creacion de trabajador", error);
            bloque_liberar(&trabajador->bloque);
            break;
        }
    }

    int fallo = activos != hilos;
    for (size_t i = 0; i < activos; i++) {
        hilo_esperar(trabajadores[i].hilo);
        fallo |= trabajadores[i].fallo;
        bloque_liberar(&trabajadores[i].bloque);
    }
    pthread_mutex_destroy(&lector.mutex);
    free(trabajadores);
    return fallo;
}

int main(int argc, char *argv[])
{
    size_t hilos, filas_por_bloque;
    if (argc != 5 || !entero_positivo(argv[3], &hilos) ||
        !entero_positivo(argv[4], &filas_por_bloque)) {
        fprintf(stderr, "Uso: %s <catalogo.csv> <medidas.csv> H N\n", argv[0]);
        fprintf(stderr, "H y N deben ser enteros positivos.\n");
        return EXIT_FAILURE;
    }

    Catalogo cat;
    if (catalogo_cargar(argv[1], &cat)) {
        return EXIT_FAILURE;
    }

    FILE *archivo = medidas_abrir(argv[2]);
    if (archivo == NULL) {
        catalogo_liberar(&cat);
        return EXIT_FAILURE;
    }

    ResultadosCompartidos resultados;
    int fallo = compartidos_init(&resultados, &cat);
    if (!fallo) {
        fallo = ejecutar(archivo, &cat, &resultados, hilos, filas_por_bloque);
        if (ferror(archivo)) {
            fprintf(stderr, "%s: error al leer las medidas\n", argv[2]);
            fallo = 1;
        }
        if (!fallo) {
            compartidos_imprimir(&resultados);
        }
        compartidos_liberar(&resultados);
    }

    fclose(archivo);
    catalogo_liberar(&cat);
    return fallo ? EXIT_FAILURE : EXIT_SUCCESS;
}
