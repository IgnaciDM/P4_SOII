#include <stdlib.h>
#include "medidas.h"

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <catalogo.csv> <XVPCA_small.csv> o <XVPCA.csv>\n", argv[0]);
        return EXIT_FAILURE;
    }

    Catalogo cat;
    if (catalogo_cargar(argv[1], &cat)) {
        return EXIT_FAILURE;
    }

    Resultados resultados;
    if (resultados_init(&resultados, &cat)) {
        catalogo_liberar(&cat);
        return EXIT_FAILURE;
    }

    FILE *archivo = medidas_abrir(argv[2]);
    if (archivo == NULL) {
        resultados_liberar(&resultados);
        catalogo_liberar(&cat);
        return EXIT_FAILURE;
    }

    char linea[L_LINEA];
    size_t numero = 1; /* La cabecera es la línea 1. */
    int estado = EXIT_SUCCESS;
    while (fgets(linea, sizeof linea, archivo)) {
        numero++;
        Medida medida;
        const char *error = medida_analizar(linea, &cat, &medida);
        if (error != NULL) {
            fprintf(stderr, "Linea %zu: %s\n", numero, error);
            estado = EXIT_FAILURE;
            break;
        }
        medida_aplicar(&medida, &resultados);
    }

    if (ferror(archivo)) {
        fprintf(stderr, "%s:%zu: error al leer las medidas\n", argv[2], numero + 1);
        estado = EXIT_FAILURE;
    }
    if (estado == EXIT_SUCCESS) {
        resultados_imprimir(&resultados, stdout);
    }

    fclose(archivo);
    resultados_liberar(&resultados);
    catalogo_liberar(&cat);
    return estado;
}
