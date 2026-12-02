#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "parser.h"

int split_fields(char *line, char *f[], int limite)
{
    if (limite < 1) {
        return -1;
    }

    size_t len = strlen(line);
    if (len > 0 && line[len - 1] == '\n') {
        line[--len] = '\0';
    }
    if (len > 0 && line[len - 1] == '\r') {
        line[len - 1] = '\0';
    }

    int n = 1;
    f[0] = line;

    // Cada coma empieza un campo, aunque este vacio.
    for (char *p = line; *p != '\0'; p++) {
        if (*p == ',') {
            if (n == limite) {
                return -1;
            }
            *p = '\0';
            f[n] = p + 1;
            n++;
        }
    }
    return n;
}

int parse_id(const char *campo, long *id)
{
    const char *inicio = campo;
    if (*inicio == '+' || *inicio == '-') {
        inicio++;
    }
    if (*inicio < '0' || *inicio > '9') {
        return 1;
    }

    char *fin;
    errno = 0;
    long numero = strtol(campo, &fin, 10);
    if (*fin != '\0' || errno == ERANGE) {
        return 1;
    }

    *id = numero;
    return 0;
}

int parse_fecha(const char *campo)
{
    if (strlen(campo) != LEN_FECHA - 1) {
        return 1;
    }

    for (int i = 0; i < LEN_FECHA - 1; i++) {
        if (i == 4 || i == 7) {
            if (campo[i] != '-') {
                return 1;
            }
        } else if (campo[i] < '0' || campo[i] > '9') {
            return 1;
        }
    }
    return 0;
}

int parse_hour(const char *campo, double *val, int *pres)
{
    if (*campo == '\0') {
        *val = 0.0;
        *pres = 0;
        return 0;
    }

    // strtod tambien acepta formatos que no son decimales.
    if (campo[strspn(campo, "0123456789.+-eE")] != '\0') {
        return 1;
    }

    char *fin;
    double numero = strtod(campo, &fin);
    if (fin == campo || *fin != '\0' || !isfinite(numero)) {
        return 1;
    }

    *val = numero;
    *pres = 1;
    return 0;
}
