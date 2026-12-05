#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "disco.h"

const char *NOMBRES[] = {"contigua", "enlazada", "indexada"};

Disco *disco;
Archivo *vivos;
int n_vivos = 0;
long tam_min, tam_max, tam_fallido;
int creados = 0, eliminados = 0;
int accesos_hechos = 0;
long accesos_totales = 0;
int muestras_frag = 0;
double suma_frag = 0, max_frag = 0;

void error(const char *mensaje) {
    printf("\nError: %s\n", mensaje);
    exit(1);
}

long leer_numero(const char *mensaje) {
    long x;
    printf("%s", mensaje);
    if (scanf("%ld", &x) != 1 || x <= 0)
        error("se esperaba un numero entero positivo");
    return x;
}

int leer_mecanismo(void) {
    char texto[20];
    printf("Mecanismo (contigua, enlazada o indexada): ");
    if (scanf("%19s", texto) != 1)
        error("falta el mecanismo");
    for (int i = 0; i < 3; i++)
        if (strcmp(texto, NOMBRES[i]) == 0 || (texto[0] == '1' + i && texto[1] == '\0'))
            return i;
    error("mecanismo desconocido");
    return 0;
}

int asignar(Archivo *a) {
    if (disco->mecanismo == CONTIGUA)
        return contigua_asignar(disco, a);
    if (disco->mecanismo == ENLAZADA)
        return enlazada_asignar(disco, a);
    return indexada_asignar(disco, a);
}

int acceder(Archivo *a, int k, int *fisico) {
    if (disco->mecanismo == CONTIGUA)
        return contigua_acceder(disco, a, k, fisico);
    if (disco->mecanismo == ENLAZADA)
        return enlazada_acceder(disco, a, k, fisico);
    return indexada_acceder(disco, a, k, fisico);
}

void imprimir_lista(const char *nombre, int *v, int n) {
    printf("        %s:", nombre);
    for (int i = 0; i < n && i < 16; i++)
        printf(" %d", v[i]);
    if (n > 16)
        printf(" ... (%d en total)", n);
    printf("\n");
}

void estado(void) {
    int huecos;
    double f = frag_externa(disco, &huecos);
    suma_frag += f;
    muestras_frag++;
    if (f > max_frag)
        max_frag = f;
    int libres = bloques_libres(disco);
    printf("        disco: %d/%d bloques usados, frag. externa %.1f%% (%d huecos)\n",
           disco->n_bloques - libres, disco->n_bloques, f * 100, huecos);
    if (disco->n_bloques <= 128)
        disco_imprimir(disco);
}

int crear(int t) {
    Archivo a;
    a.id = creados + 1;
    a.tam = tam_min + rand() % (tam_max - tam_min + 1);
    if (!asignar(&a)) {
        tam_fallido = a.tam;
        printf("[%4ds] No se pudo crear el archivo %d (%.1f KB)\n", t, a.id, a.tam / 1024.0);
        return 0;
    }
    creados++;
    vivos[n_vivos++] = a;
    printf("[%4ds] Creado archivo %d (%.1f KB) en %d bloques\n",
           t, a.id, a.tam / 1024.0, a.n_datos + a.n_indices);
    if (a.n_indices > 0)
        imprimir_lista("indices", a.indices, a.n_indices);
    imprimir_lista("datos", a.bloques, a.n_datos);
    return 1;
}

void eliminar(int t) {
    if (n_vivos == 0) {
        printf("[%4ds] No hay archivos para eliminar\n", t);
        return;
    }
    int i = rand() % n_vivos;
    printf("[%4ds] Eliminado archivo %d, libera %d bloques\n",
           t, vivos[i].id, vivos[i].n_datos + vivos[i].n_indices);
    archivo_liberar(disco, &vivos[i]);
    vivos[i] = vivos[n_vivos - 1];
    n_vivos--;
    eliminados++;
}

void acceder_aleatorio(int t) {
    if (n_vivos == 0) {
        printf("[%4ds] No hay archivos para acceder\n", t);
        return;
    }
    Archivo *a = &vivos[rand() % n_vivos];
    long posicion = rand() % a->tam;
    int k = posicion / datos_por_bloque(disco);
    int fisico;
    int accesos = acceder(a, k, &fisico);
    accesos_hechos++;
    accesos_totales += accesos;
    printf("[%4ds] Acceso al archivo %d, posicion %ld (bloque logico %d de %d)"
           " -> bloque fisico %d, %d acceso(s)\n",
           t, a->id, posicion, k, a->n_datos, fisico, accesos);
}

void estadisticas(int t) {
    int libres = bloques_libres(disco);
    int usados = disco->n_bloques - libres;
    long capacidad = (long)disco->n_bloques * disco->tam_bloque;
    long datos = 0, overhead = 0, interna = 0;
    for (int i = 0; i < n_vivos; i++) {
        Archivo *a = &vivos[i];
        datos += a->tam;
        interna += (long)a->n_datos * datos_por_bloque(disco) - a->tam;
        if (disco->mecanismo == ENLAZADA)
            overhead += (long)a->n_datos * TAM_PUNTERO;
        overhead += (long)a->n_indices * disco->tam_bloque;
    }
    int huecos;
    double f = frag_externa(disco, &huecos);

    printf("\n=========== Estadisticas (%s) ===========\n", NOMBRES[disco->mecanismo]);
    printf("Tiempo simulado:            %d s\n", t);
    printf("Bloques usados:             %d de %d (%.1f%%)\n",
           usados, disco->n_bloques, 100.0 * usados / disco->n_bloques);
    printf("Datos guardados:            %.1f KB (%.1f%% de la capacidad)\n",
           datos / 1024.0, 100.0 * datos / capacidad);
    printf("Punteros y bloques indice:  %.1f KB\n", overhead / 1024.0);
    printf("Fragmentacion interna:      %.1f KB\n", interna / 1024.0);
    printf("Archivos creados:           %d\n", creados);
    printf("Archivos eliminados:        %d\n", eliminados);
    printf("Archivos en disco:          %d\n", n_vivos);
    printf("Frag. externa final:        %.1f%% (%d huecos, %d bloques libres)\n",
           f * 100, huecos, libres);
    printf("Frag. externa promedio:     %.1f%%\n", muestras_frag ? 100 * suma_frag / muestras_frag : 0);
    printf("Frag. externa maxima:       %.1f%%\n", max_frag * 100);
    if (accesos_hechos > 0)
        printf("Accesos simulados:          %d, promedio %.2f accesos por bloque\n",
               accesos_hechos, (double)accesos_totales / accesos_hechos);
    else
        printf("Accesos simulados:          0 (termino antes de los 30 s)\n");
    if (disco->n_bloques <= 1024) {
        printf("\nMapa final del disco ('.' = libre, letra = archivo):\n");
        disco_imprimir(disco);
    }
}

int main(int argc, char *argv[]) {
    int velocidad = 1;
    unsigned semilla = time(NULL);
    if (argc > 3) {
        printf("Uso: %s [velocidad] [semilla]\n", argv[0]);
        return 1;
    }
    if (argc > 1) {
        velocidad = atoi(argv[1]);
        if (velocidad < 1)
            error("la velocidad debe ser un entero >= 1");
    }
    if (argc > 2)
        semilla = strtoul(argv[2], NULL, 10);
    srand(semilla);

    long disco_mb = leer_numero("Tamano del disco (MB): ");
    long bloque_kb = leer_numero("Tamano de bloque (KB): ");
    int mecanismo = leer_mecanismo();
    long min_kb = leer_numero("Tamano minimo de archivo (KB): ");
    long max_kb = leer_numero("Tamano maximo de archivo (KB): ");

    if (bloque_kb > disco_mb * 1024)
        error("el bloque no puede ser mas grande que el disco");
    if (min_kb > max_kb)
        error("el tamano minimo no puede ser mayor que el maximo");
    if (max_kb > disco_mb * 1024)
        error("el tamano maximo de archivo no puede superar el disco");
    long n_bloques = disco_mb * 1024 / bloque_kb;
    if (n_bloques > 10000000)
        error("demasiados bloques (maximo 10.000.000)");

    disco = disco_crear(n_bloques, bloque_kb * 1024, mecanismo);
    vivos = malloc(n_bloques * sizeof(Archivo));
    tam_min = min_kb * 1024;
    tam_max = max_kb * 1024;

    printf("\nDisco de %ld MB en %ld bloques de %ld KB, asignacion %s.\n",
           disco_mb, n_bloques, bloque_kb, NOMBRES[mecanismo]);
    printf("Archivos entre %ld y %ld KB. Semilla %u, velocidad x%d.\n\n",
           min_kb, max_kb, semilla, velocidad);

    int t = 0;
    while (1) {
        usleep(1000000 / velocidad);
        t++;
        if (t >= 30 && t % 5 == 0) {
            eliminar(t);
            estado();
            acceder_aleatorio(t);
        }
        if (t % 2 == 0) {
            if (!crear(t))
                break;
            estado();
        }
    }

    int libres = bloques_libres(disco);
    int necesarios = dividir_arriba(tam_fallido, disco->tam_bloque);
    if (mecanismo == CONTIGUA && libres >= necesarios)
        printf("\nFin por fragmentacion externa: hay %d bloques libres pero ningun hueco de %d bloques seguidos.\n",
               libres, necesarios);
    else
        printf("\nFin por falta de espacio: quedan %d bloques libres.\n", libres);

    estadisticas(t);

    for (int i = 0; i < n_vivos; i++)
        archivo_liberar(disco, &vivos[i]);
    free(vivos);
    disco_destruir(disco);
    return 0;
}
