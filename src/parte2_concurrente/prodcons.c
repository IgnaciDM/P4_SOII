#include <stdlib.h>
#include "concurrente.h"

typedef struct {
    Bloque *bloques;
    size_t capacidad;
    size_t entrada;
    size_t salida;
    size_t ocupados;
    int cerrado;
    pthread_mutex_t mutex;
    pthread_cond_t hay_datos;
    pthread_cond_t hay_espacio;
} Monitor;

typedef struct {
    pthread_t hilo;
    Monitor *monitor;
    const Catalogo *cat;
    ResultadosCompartidos *resultados;
    Bloque bloque;
    int fallo;
} Consumidor;

static void monitor_liberar_bloques(Monitor *monitor, size_t reservados)
{
    for (size_t i = 0; i < reservados; i++) {
        bloque_liberar(&monitor->bloques[i]);
    }
    free(monitor->bloques);
}

static int monitor_init_sincronizacion(Monitor *monitor)
{
    int error = pthread_mutex_init(&monitor->mutex, NULL);
    if (error != 0) {
        error_pthread("Mutex del buffer", error);
        return 1;
    }
    error = pthread_cond_init(&monitor->hay_datos, NULL);
    if (error != 0) {
        error_pthread("Condicion de datos", error);
        pthread_mutex_destroy(&monitor->mutex);
        return 1;
    }
    error = pthread_cond_init(&monitor->hay_espacio, NULL);
    if (error != 0) {
        error_pthread("Condicion de espacio", error);
        pthread_cond_destroy(&monitor->hay_datos);
        pthread_mutex_destroy(&monitor->mutex);
        return 1;
    }
    return 0;
}

static int monitor_init(Monitor *monitor, size_t capacidad, size_t filas_por_bloque)
{
    *monitor = (Monitor){.capacidad = capacidad};
    monitor->bloques = calloc(capacidad, sizeof *monitor->bloques);
    if (monitor->bloques == NULL) {
        perror("Reserva del buffer circular");
        return 1;
    }

    for (size_t i = 0; i < capacidad; i++) {
        if (bloque_init(&monitor->bloques[i], filas_por_bloque)) {
            monitor_liberar_bloques(monitor, i);
            return 1;
        }
    }

    if (monitor_init_sincronizacion(monitor)) {
        monitor_liberar_bloques(monitor, capacidad);
        return 1;
    }
    return 0;
}

static void monitor_insertar(Monitor *monitor, Bloque *bloque)
{
    pthread_mutex_lock(&monitor->mutex);
    while (monitor->ocupados == monitor->capacidad) {
        pthread_cond_wait(&monitor->hay_espacio, &monitor->mutex);
    }

    /* El productor entrega el bloque lleno y recibe un bloque libre. */
    Bloque libre = monitor->bloques[monitor->entrada];
    monitor->bloques[monitor->entrada] = *bloque;
    *bloque = libre;
    monitor->entrada = (monitor->entrada + 1) % monitor->capacidad;
    monitor->ocupados++;

    pthread_cond_signal(&monitor->hay_datos);
    pthread_mutex_unlock(&monitor->mutex);
}

static int monitor_extraer(Monitor *monitor, Bloque *bloque)
{
    pthread_mutex_lock(&monitor->mutex);
    while (monitor->ocupados == 0 && !monitor->cerrado) {
        pthread_cond_wait(&monitor->hay_datos, &monitor->mutex);
    }
    if (monitor->ocupados == 0) {
        pthread_mutex_unlock(&monitor->mutex);
        return 0;
    }

    /* El consumidor sustituye el bloque extraído por el suyo ya procesado. */
    Bloque lleno = monitor->bloques[monitor->salida];
    bloque->nelems = 0;
    monitor->bloques[monitor->salida] = *bloque;
    *bloque = lleno;
    monitor->salida = (monitor->salida + 1) % monitor->capacidad;
    monitor->ocupados--;

    pthread_cond_signal(&monitor->hay_espacio);
    pthread_mutex_unlock(&monitor->mutex);
    return 1;
}

static void monitor_cerrar(Monitor *monitor)
{
    pthread_mutex_lock(&monitor->mutex);
    monitor->cerrado = 1;
    /* Todos los consumidores que esperan deben poder observar el cierre. */
    pthread_cond_broadcast(&monitor->hay_datos);
    pthread_mutex_unlock(&monitor->mutex);
}

static void monitor_liberar(Monitor *monitor)
{
    pthread_cond_destroy(&monitor->hay_espacio);
    pthread_cond_destroy(&monitor->hay_datos);
    pthread_mutex_destroy(&monitor->mutex);
    monitor_liberar_bloques(monitor, monitor->capacidad);
}

static void *consumir(void *argumento)
{
    Consumidor *consumidor = argumento;
    while (monitor_extraer(consumidor->monitor, &consumidor->bloque)) {
        consumidor->fallo |= bloque_procesar(&consumidor->bloque, consumidor->cat,
                                             consumidor->resultados);
    }
    return NULL;
}

static void producir(Monitor *monitor, Bloque *bloque, FILE *archivo, size_t filas_por_bloque)
{
    bloque_leer(bloque, archivo, filas_por_bloque);
    while (bloque->nelems > 0) {
        monitor_insertar(monitor, bloque);
        bloque_leer(bloque, archivo, filas_por_bloque);
    }
}

static int ejecutar(Monitor *monitor, FILE *archivo, const Catalogo *cat,
                    ResultadosCompartidos *resultados, size_t hilos, size_t filas_por_bloque)
{
    Consumidor *consumidores = calloc(hilos, sizeof *consumidores);
    if (consumidores == NULL) {
        perror("Reserva de consumidores");
        return 1;
    }

    Bloque bloque_productor;
    if (bloque_init(&bloque_productor, filas_por_bloque)) {
        free(consumidores);
        return 1;
    }

    size_t activos = 0;
    for (; activos < hilos; activos++) {
        Consumidor *consumidor = &consumidores[activos];
        consumidor->monitor = monitor;
        consumidor->cat = cat;
        consumidor->resultados = resultados;
        if (bloque_init(&consumidor->bloque, filas_por_bloque)) {
            break;
        }
        int error = pthread_create(&consumidor->hilo, NULL, consumir, consumidor);
        if (error != 0) {
            error_pthread("Creacion de consumidor", error);
            bloque_liberar(&consumidor->bloque);
            break;
        }
    }

    int fallo = activos != hilos;
    if (!fallo) {
        producir(monitor, &bloque_productor, archivo, filas_por_bloque);
    }
    monitor_cerrar(monitor);

    for (size_t i = 0; i < activos; i++) {
        hilo_esperar(consumidores[i].hilo);
        fallo |= consumidores[i].fallo;
        bloque_liberar(&consumidores[i].bloque);
    }
    bloque_liberar(&bloque_productor);
    free(consumidores);
    return fallo;
}

int main(int argc, char *argv[])
{
    size_t hilos, filas_por_bloque, capacidad;
    if (argc != 6 || !entero_positivo(argv[3], &hilos) ||
        !entero_positivo(argv[4], &filas_por_bloque) ||
        !entero_positivo(argv[5], &capacidad)) {
        fprintf(stderr, "Uso: %s <catalogo.csv> <medidas.csv> H N B\n", argv[0]);
        fprintf(stderr, "H, N y B deben ser enteros positivos.\n");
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
        Monitor monitor;
        fallo = monitor_init(&monitor, capacidad, filas_por_bloque);
        if (!fallo) {
            fallo = ejecutar(&monitor, archivo, &cat, &resultados, hilos, filas_por_bloque);
            monitor_liberar(&monitor);
        }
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
