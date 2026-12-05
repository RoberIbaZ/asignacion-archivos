#include <stdio.h>
#include <stdlib.h>
#include "disco.h"

Disco *disco_crear(int n_bloques, int tam_bloque, int mecanismo) {
    Disco *d = malloc(sizeof(Disco));
    d->n_bloques = n_bloques;
    d->tam_bloque = tam_bloque;
    d->mecanismo = mecanismo;
    d->dueno = malloc(n_bloques * sizeof(int));
    d->siguiente = malloc(n_bloques * sizeof(int));
    for (int i = 0; i < n_bloques; i++) {
        d->dueno[i] = LIBRE;
        d->siguiente[i] = -1;
    }
    return d;
}

void disco_destruir(Disco *d) {
    free(d->dueno);
    free(d->siguiente);
    free(d);
}

int bloques_libres(Disco *d) {
    int libres = 0;
    for (int i = 0; i < d->n_bloques; i++)
        if (d->dueno[i] == LIBRE)
            libres++;
    return libres;
}

int buscar_libre(Disco *d, int desde) {
    for (int i = desde; i < d->n_bloques; i++)
        if (d->dueno[i] == LIBRE)
            return i;
    return -1;
}

int datos_por_bloque(Disco *d) {
    if (d->mecanismo == ENLAZADA)
        return d->tam_bloque - TAM_PUNTERO;
    return d->tam_bloque;
}

int dividir_arriba(long a, long b) {
    return (a + b - 1) / b;
}

double frag_externa(Disco *d, int *huecos) {
    int libres = 0, mayor = 0, actual = 0;
    *huecos = 0;
    for (int i = 0; i < d->n_bloques; i++) {
        if (d->dueno[i] == LIBRE) {
            if (actual == 0)
                (*huecos)++;
            actual++;
            libres++;
            if (actual > mayor)
                mayor = actual;
        } else {
            actual = 0;
        }
    }
    if (libres == 0)
        return 0;
    return 1.0 - (double)mayor / libres;
}

void disco_imprimir(Disco *d) {
    for (int i = 0; i < d->n_bloques; i++) {
        if (d->dueno[i] == LIBRE)
            putchar('.');
        else
            putchar('A' + d->dueno[i] % 26);
        if (i % 64 == 63 || i == d->n_bloques - 1)
            putchar('\n');
    }
}

void archivo_liberar(Disco *d, Archivo *a) {
    for (int i = 0; i < a->n_datos; i++) {
        d->dueno[a->bloques[i]] = LIBRE;
        d->siguiente[a->bloques[i]] = -1;
    }
    for (int i = 0; i < a->n_indices; i++) {
        d->dueno[a->indices[i]] = LIBRE;
        d->siguiente[a->indices[i]] = -1;
    }
    free(a->bloques);
    free(a->indices);
    a->bloques = NULL;
    a->indices = NULL;
}
