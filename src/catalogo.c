#include <stdio.h>
#include <stdlib.h> // Necesario para atof
#include "common.h"
#include "catalogo.h"
#include "resultados.h"
#include "parser.h"


int main(int argc, char *argv[]){
    if (argc!=3){
        printf("Uso: %s <catalogo.csv> <XVPCA_small.csv> o <XVPCA.csv>\n", argv[0]);
        return 1;
    }
    /*
    El programa cargará el catálogo (pasado por argumento), inicializará los resultados y recorrerá
    el fichero de medidas una sola vez. Por cada fila, analizará sus 24 campos horarios y actualizará
    los extremos y contadores del ID correspondiente. Finalmente, imprimirá los resultados y
    liberará los recursos.
    */
    char *catal_csv = argv[1];
    char *xvpca_csv = argv[2];

    /*
    Catalogo cat;
    Resultados res;
    if (catalogo_cargar(catal_csv, &cat) != 0){
        return EXIT_FAILURE;
    }
    if (resultados_init(&res, &cat) != 0){
        return EXIT_FAILURE;
    }
    */

    FILE *fd = fopen(xvpca_csv, "r");
    if (fd == NULL) {
        printf("Error al abrir el archivo");
        return 1;
    }    

    /*El fichero grande no debe cargarse entero en memoria. Se debe diferenciar los campos vacíos
    de los ceros y comprobar los límites de las estructuras. Aunque el formato esté normalizado, no
    se debe utilizar un método que omita los campos vacíos: strtok no conserva estos campos
    entre separadores consecutivos. Si se usa conversión numérica, comprobad que consume todo
    el campo.*/
    char line[L_LINEA];
    long n = 1;           
    while (fgets(line, sizeof line, fd)) {
        n++;
        char *f[NUM_CAMPOS + 1];
        long id;
        double val[NUM_HORAS];
        int pres[NUM_HORAS];
        
        /*

        if (split_fields(line, f, NUM_CAMPOS + 1) != NUM_CAMPOS){
            printf("%d no tiene 26 campos",n);
        }
        if (parse_id(f[0], &id) || !catalogo_contiene(&cat, id)){
            printf("%d ID no válido",n);
        }
        if (parse_fecha(f[1])){
            printf("%d fecha no válida",n);
        }
        */


        /*
        for (int h = 0; h < NUM_HORAS; h++){
            if (parse_hour(f[2 + h], &val[h], &pres[h])){
                fallo("%d valor horario no válido",n);
            }
        }

        for (int h = 0; h < NUM_HORAS; h++) {
            if (pres[h]){
                resultados_actualizar(&res, id, f[1], h + 1, val[h]);
            } else{
                resultados_contar_ausente(&res, id);
            }
        }
        */
        


    }


    //resultados_imprimir(&res, stdout);
    fclose(fd);
    //resultados_liberar(&res);
    //catalogo_liberar(&cat);

    return 0;
}