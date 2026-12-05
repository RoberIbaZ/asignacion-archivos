#ifndef DISCO_H
#define DISCO_H

#define LIBRE -1
#define TAM_PUNTERO 4

enum { CONTIGUA, ENLAZADA, INDEXADA };

typedef struct {
    int id;
    long tam;
    int n_datos;
    int *bloques;
    int n_indices;
    int *indices;
} Archivo;

typedef struct {
    int n_bloques;
    int tam_bloque;
    int mecanismo;
    int *dueno;
    int *siguiente;
} Disco;

Disco *disco_crear(int n_bloques, int tam_bloque, int mecanismo);
void disco_destruir(Disco *d);
int bloques_libres(Disco *d);
int buscar_libre(Disco *d, int desde);
int datos_por_bloque(Disco *d);
int dividir_arriba(long a, long b);
double frag_externa(Disco *d, int *huecos);
void disco_imprimir(Disco *d);
void archivo_liberar(Disco *d, Archivo *a);

/*
 * asignar: recibe a->id y a->tam ya puestos. Si hay espacio, marca los bloques
 * en d->dueno, llena n_datos, bloques (en orden logico), n_indices e indices,
 * y devuelve 1. Si no hay espacio devuelve 0 sin tocar el disco.
 * acceder: deja en *fisico el bloque fisico del bloque logico k y devuelve
 * la cantidad de accesos a disco que se necesitaron.
 */
int contigua_asignar(Disco *d, Archivo *a);
int enlazada_asignar(Disco *d, Archivo *a);
int indexada_asignar(Disco *d, Archivo *a);
int contigua_acceder(Disco *d, Archivo *a, int k, int *fisico);
int enlazada_acceder(Disco *d, Archivo *a, int k, int *fisico);
int indexada_acceder(Disco *d, Archivo *a, int k, int *fisico);

#endif
