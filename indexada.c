#include <stdlib.h>
#include "disco.h"

/* el ultimo puntero de cada bloque indice apunta al siguiente bloque indice */
int punteros_por_indice(Disco *d) {
    return d->tam_bloque / TAM_PUNTERO - 1;
}

int indexada_asignar(Disco *d, Archivo *a) {
    int n = dividir_arriba(a->tam, d->tam_bloque);
    int m = dividir_arriba(n, punteros_por_indice(d));
    if (bloques_libres(d) < n + m)
        return 0;

    a->n_indices = m;
    a->indices = malloc(m * sizeof(int));
    int b = -1;
    for (int i = 0; i < m; i++) {
        b = buscar_libre(d, b + 1);
        a->indices[i] = b;
        d->dueno[b] = a->id;
        if (i > 0)
            d->siguiente[a->indices[i - 1]] = b;
    }

    a->n_datos = n;
    a->bloques = malloc(n * sizeof(int));
    for (int k = 0; k < n; k++) {
        b = buscar_libre(d, b + 1);
        a->bloques[k] = b;
        d->dueno[b] = a->id;
    }
    return 1;
}

int indexada_acceder(Disco *d, Archivo *a, int k, int *fisico) {
    int b = a->indices[0];
    int accesos = 1;
    for (int i = 0; i < k / punteros_por_indice(d); i++) {
        b = d->siguiente[b];
        accesos++;
    }
    *fisico = a->bloques[k];
    return accesos + 1;
}
