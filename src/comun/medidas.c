#include "medidas.h"
#include "parser.h"

FILE *medidas_abrir(const char *ruta)
{
    FILE *archivo = fopen(ruta, "r");
    if (archivo == NULL) {
        perror(ruta);
        return NULL;
    }

    char cabecera[L_LINEA];
    if (fgets(cabecera, sizeof cabecera, archivo) == NULL) {
        fprintf(stderr, "Linea 1: falta la cabecera\n");
        fclose(archivo);
        return NULL;
    }
    return archivo;
}

const char *medida_analizar(char *linea, const Catalogo *cat, Medida *medida)
{
    char *campos[NUM_CAMPOS];
    if (split_fields(linea, campos, NUM_CAMPOS) != NUM_CAMPOS) {
        return "no tiene 26 campos";
    }
    if (parse_id(campos[0], &medida->id) || !catalogo_contiene(cat, medida->id)) {
        return "ID no valido";
    }
    if (parse_fecha(campos[1])) {
        return "fecha no valida";
    }
    medida->fecha = campos[1];

    for (int h = 0; h < NUM_HORAS; h++) {
        if (parse_hour(campos[2 + h], &medida->valores[h], &medida->presentes[h])) {
            return "valor horario no valido";
        }
    }
    return NULL;
}

void medida_aplicar(const Medida *medida, Resultados *resultados)
{
    for (int h = 0; h < NUM_HORAS; h++) {
        if (medida->presentes[h]) {
            resultados_actualizar(resultados, medida->id, medida->fecha,
                                   h + 1, medida->valores[h]);
        } else {
            resultados_contar_ausente(resultados, medida->id);
        }
    }
}
