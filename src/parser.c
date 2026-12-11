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

    /* 
    Calcula la longitud de la cadena y elimina los caracteres invisibles de salto de línea
    al final (\n en Linux/macOS y \r\n en Windows), reemplazándolos por el carácter nulo (\0)
    que marca el fin de un string en C.
    */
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
    // Si el primer carácter es un signo (+ o -), avanza una posición.
    if (*inicio == '+' || *inicio == '-') {
        inicio++;
    }
    // Comprueba que el siguiente carácter sea obligatoriamente un dígito (0 al 9). Nota: Esto evita que strtol acepte espacios en blanco al principio de la cadena.
    if (*inicio < '0' || *inicio > '9') {
        return 1;
    }

    char *fin;
    errno = 0;
    // Usa strtol(campo, &fin, 10) para leer el texto en base 10, lo convierte a un long. El puntero fin quedará apuntando al primer carácter que no sea un número.
    long numero = strtol(campo, &fin, 10);
    // fin!=\0 consideramos invalido si hay algun espacio o caracter extra. "123 " o "123abc"
    //I con ERANGE si se ha desbordado porque no cabia en el long
    if (*fin != '\0' || errno == ERANGE) {
        return 1;
    }

    *id = numero;
    return 0;
}

int parse_fecha(const char *campo){

    //LEN_FECHA es 11 (10 caracteres para la fecha + 1 byte para el carácter nulo '\0'), verifica que la cadena mida exactamente 10 caracteres.
    if (strlen(campo) != LEN_FECHA - 1) {
        return 1;
    }

    for (int i = 0; i < LEN_FECHA - 1; i++) {
        // Índices 4 y 7: Comprueba que haya exactamente un guion ('-').
        if (i == 4 || i == 7) {
            if (campo[i] != '-') {
                return 1;
            }
        // Resto de índices: Comprueba que cada carácter sea un dígito entre '0' y '9'.
        } else if (campo[i] < '0' || campo[i] > '9') {
            return 1;
        }
    }
    return 0;
}

int parse_hour(const char *campo, double *val, int *pres){
    // Si la columna esta vacia no lo trata como error (dice que no esta presente=0 y pone el valor a 0)
    if (*campo == '\0') {
        *val = 0.0;
        *pres = 0;
        return 0;
    }

    /*
    strspn cuenta cuántos caracteres consecutivos desde el inicio
    pertenecen exclusivamente al conjunto "0123456789.+-eE".
    Si no llega hasta el final de la cadena ('\0'),
    significa que hay algún carácter prohibido 
    */
    if (campo[strspn(campo, "0123456789.+-eE")] != '\0') {
        return 1;
    }

    char *fin;
    double numero = strtod(campo, &fin);//Convierte en double

    /*
    fin == campo: Rechaza cadenas que solo tenían símbolos sin dígitos (por ejemplo, "+", "." o "e").
    *fin != '\0': Rechaza formatos mal construidos donde strtod se detuvo a mitad de camino (por ejemplo, "12.3.4" o "10+5").
    !isfinite(numero): Rechaza números tan extremadamente grandes que desbordan a infinito (HUGE_VAL / inf) o dan NaN.*/
    if (fin == campo || *fin != '\0' || !isfinite(numero)) {
        return 1;
    }

    *val = numero;
    *pres = 1;
    return 0;
}
