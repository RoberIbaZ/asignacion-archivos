#include <stdlib.h>
#include "disco.h"

int contigua_asignar(Disco *d, Archivo *a) {
    int n = dividir_arriba(a->tam, d->tam_bloque);
    int inicio = 0, largo = 0;
    for (int i = 0; i < d->n_bloques && largo < n; i++) {
        if (d->dueno[i] == LIBRE) {
            if (largo == 0)
                inicio = i;
            largo++;
        } else {
            largo = 0;
        }
    }
    if (largo < n)
        return 0;

    a->n_datos = n;
    a->bloques = malloc(n * sizeof(int));
    for (int k = 0; k < n; k++) {
        a->bloques[k] = inicio + k;
        d->dueno[inicio + k] = a->id;
    }
    a->n_indices = 0;
    a->indices = NULL;
    return 1;
}

int contigua_acceder(Disco *d, Archivo *a, int k, int *fisico) {
    (void)d;
    *fisico = a->bloques[0] + k;
    return 1;
}
