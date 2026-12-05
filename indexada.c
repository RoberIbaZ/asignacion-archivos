#include "disco.h"

int indexada_asignar(Disco *d, Archivo *a) {
    (void)d;
    (void)a;
    return 0;
}

int indexada_acceder(Disco *d, Archivo *a, int k, int *fisico) {
    (void)d;
    (void)a;
    (void)k;
    *fisico = -1;
    return 0;
}
