#ifndef CATALOGO_H
#define CATALOGO_H

typedef struct {
    long id;
    const char *codi_eoi;
    const char *estacion;
    int magnitud;
    const char *contaminante;
    const char *unidad;
    char *texto; /* Memoria que contiene los campos de texto de la entrada. */
} EntradaCatalogo;

typedef struct {
    EntradaCatalogo *entradas; /* La posicion i corresponde al ID i. */
    long k;
} Catalogo;

/* Inicializa el catalogo. Devuelve 0 al cargarlo o 1 si queda vacio por error. */
int catalogo_cargar(const char *ruta, Catalogo *cat);
int catalogo_contiene(const Catalogo *cat, long id);
void catalogo_liberar(Catalogo *cat);

#endif /* CATALOGO_H */
