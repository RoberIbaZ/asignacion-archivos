#include <stdlib.h>
#include "disco.h"

int enlazada_asignar(Disco *d, Archivo *a) {
    int n = dividir_arriba(a->tam, datos_por_bloque(d));
    if (bloques_libres(d) < n)
        return 0;

    a->n_datos = n;
    a->bloques = malloc(n * sizeof(int));
    int b = -1;
    for (int k = 0; k < n; k++) {
        b = buscar_libre(d, b + 1);
        a->bloques[k] = b;
        d->dueno[b] = a->id;
        if (k > 0)
            d->siguiente[a->bloques[k - 1]] = b;
    }
    d->siguiente[b] = -1;
    a->n_indices = 0;
    a->indices = NULL;
    return 1;
}

int enlazada_acceder(Disco *d, Archivo *a, int k, int *fisico) {
    int b = a->bloques[0];
    int accesos = 1;
    for (int i = 0; i < k; i++) {
        b = d->siguiente[b];
        accesos++;
    }
    *fisico = b;
    return accesos;
}
