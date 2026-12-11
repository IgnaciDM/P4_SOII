#include <stdio.h>
#include <stdlib.h>
#include "common.h"
#include "catalogo.h"
#include "resultados.h"
#include "parser.h"


int main(int argc, char *argv[]){
    if (argc!=3){
        fprintf(stderr, "Uso: %s <catalogo.csv> <XVPCA_small.csv> o <XVPCA.csv>\n", argv[0]);
        return EXIT_FAILURE;
    }
}