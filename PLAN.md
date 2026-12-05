# Plan Tarea 3: Simulador de asignación de archivos en disco

Entrega: **lunes 30/11/2026, 23:59** por Canvas. Sin extensión de plazo.
Invocación: `./simulador [velocidad] [semilla]`. Los parámetros del disco se piden por teclado.
Compilación: `gcc -Wall -Wextra -std=c17`. Tiene que compilar y correr en UNIX (probar también en Linux).

## Qué hay que entregar

1. Programa en C que:
   - Pide por input: **tamaño del disco (MB)**, **tamaño de bloque (KB)**, **mecanismo** (contigua, enlazada o indexada) y **rango de tamaños de archivo** (mín. y máx. en KB).
   - Divide el disco en bloques y lleva el registro de libres/ocupados.
   - **Cada 2 s** crea un archivo de tamaño aleatorio dentro del rango y le asigna bloques según el mecanismo, **contando el espacio de punteros y bloques índice**.
   - Desde los **30 s**, **cada 5 s**:
     - elimina un archivo aleatorio y libera sus bloques;
     - accede a una posición lógica aleatoria de un archivo aleatorio: muestra la posición, el **bloque físico** y la **cantidad de accesos** para llegar a él.
   - Registra la **fragmentación externa** del disco durante toda la corrida.
   - Si no hay espacio para un archivo nuevo (o, en contigua, no hay un hueco lo bastante grande), **termina** y muestra estadísticas: uso del disco, archivos creados y eliminados, fragmentación externa y promedio de accesos.
2. **README**: cómo compilar y ejecutar, y una explicación breve de cómo funciona.
3. **Video de máx. 12 minutos** con la demo y la explicación de todo lo pedido.
4. Ojo: puede haber **interrogación oral** → los dos tenemos que entender el programa entero, no solo nuestra parte.

## Decisiones técnicas

| Tema | Decisión | Por qué |
|---|---|---|
| Lenguaje | C (C17), `make` | Igual que T1 y T2. Requisito UNIX. |
| Concurrencia | **Un solo hilo**: un ciclo que avanza 1 "segundo" por vuelta (`t++`) y decide qué eventos tocan | No pide hilos. Sin locks ni carreras: más fácil de defender en la oral. |
| Reloj | `t % 2 == 0` → crear. `t >= 30 && t % 5 == 0` → eliminar y acceder. Orden dentro del mismo segundo: eliminar, acceder, crear | Cumple los tiempos exactos del enunciado. |
| Velocidad | `./simulador 10` corre 10 veces más rápido (`usleep(1000000 / velocidad)`). Por defecto 1 (tiempo real) | Para probar sin esperar minutos. El video se graba en tiempo real. |
| Aleatoriedad | `rand()` con `srand(semilla)`; semilla opcional por argumento, si no `time(NULL)` | Corridas repetibles para pruebas y para el video. |
| Entrada | `scanf` desde stdin con validación (números positivos, bloque ≤ disco, mín ≤ máx, máx ≤ disco) | Permite también `./simulador < pruebas/caso.txt`. |
| Unidades | Todo se pasa a **bytes** al leer. `n_bloques = disco_MB * 1024 / bloque_KB` | Evita errores de unidades. |
| Puntero | **4 bytes** (un `int` con el número de bloque) | Estándar en los apuntes. |
| Mapa del disco | `int dueno[n_bloques]`: `-1` libre, si no el id del archivo | Un solo arreglo para libres/ocupados y para saber de quién es cada bloque. |
| Seguimiento | Cada archivo guarda `int *bloques` con sus bloques de datos en **orden lógico** + sus bloques índice | El enunciado pide seguimiento en todo momento de qué bloques tiene cada archivo. |
| Acceso a posición | Se sortea un **byte** `0..tam-1` → bloque lógico `k = byte / datos_por_bloque` | "Posición lógica" = byte del archivo. |
| Accesos contados | No contamos el directorio (está en memoria). Solo lecturas de bloques del disco | Criterio simple y fácil de explicar. |

### Por mecanismo

| | Contigua | Enlazada | Indexada |
|---|---|---|---|
| Búsqueda de espacio | **First-fit**: primer hueco de `n` bloques seguidos | Los primeros `n` bloques libres, recorriendo el disco | Igual que enlazada (bloques de datos + índices) |
| Datos útiles por bloque | `B` | `B - 4` (el puntero al siguiente ocupa 4 bytes) | `B` |
| Bloques extra | 0 | 0 (el costo está dentro de cada bloque) | Bloques índice: cada uno guarda `B/4 - 1` punteros a datos + 1 puntero al siguiente índice (**índices enlazados**) |
| Bloques del archivo | `ceil(tam / B)` | `ceil(tam / (B-4))` | `ceil(tam / B)` + `ceil(datos / (B/4 - 1))` |
| Localizar bloque lógico `k` | físico = `inicio + k` → **1 acceso** | seguir `siguiente[]` desde el primero → **k + 1 accesos** | leer `k / (B/4-1) + 1` bloques índice + 1 de datos |
| Cuándo termina | No hay hueco contiguo suficiente (aunque sí haya bloques libres → fragmentación externa) | Bloques libres < necesarios | Bloques libres < necesarios |

- Enlazada: arreglo global `int siguiente[n_bloques]` (−1 = fin del archivo). El acceso **recorre de verdad** la cadena contando pasos.
- Indexada: los bloques índice se encadenan con el mismo `siguiente[]`; el acceso recorre la cadena de índices y luego toma `bloques[k]`.

### Fragmentación

- **Externa**: `1 - (hueco libre más grande / total de bloques libres)`, más la cantidad de huecos. Se calcula después de cada evento y se guarda el promedio y el máximo. En enlazada e indexada el número se muestra igual, pero en el README explicamos que ahí no impide asignar (cualquier bloque libre sirve).
- **Interna** (extra, barato): bytes sin usar en el último bloque de cada archivo. Sirve para comparar los mecanismos en el video.

### Estadísticas finales

Tiempo simulado, motivo de término, bloques usados/total (%), bytes de datos vs. bytes de *overhead* (punteros + bloques índice), archivos creados, eliminados y vivos, fragmentación externa final/promedio/máxima, fragmentación interna, accesos realizados y **promedio de accesos**.

## Contrato entre módulos (definir PRIMERO, juntos: paso 0)

`disco.h`:

```c
#define LIBRE -1
#define TAM_PUNTERO 4
enum { CONTIGUA, ENLAZADA, INDEXADA };

typedef struct {
    int id;
    long tam;          /* bytes */
    int n_datos;
    int *bloques;      /* bloques de datos en orden lógico */
    int n_indices;
    int *indices;      /* solo indexada */
} Archivo;

typedef struct {
    int n_bloques;
    int tam_bloque;    /* bytes */
    int mecanismo;
    int *dueno;        /* LIBRE o id del archivo */
    int *siguiente;    /* enlazada / cadena de índices */
} Disco;

/* disco.c */
Disco *disco_crear(int n_bloques, int tam_bloque, int mecanismo);
void   disco_destruir(Disco *d);
int    bloques_libres(Disco *d);
int    buscar_libre(Disco *d, int desde);          /* primer bloque libre desde 'desde', -1 si no hay */
double frag_externa(Disco *d, int *huecos);
void   disco_imprimir(Disco *d);                   /* mapa compacto, para el video */

/* contigua.c / enlazada.c / indexada.c: devuelven 0 si no se pudo asignar */
int  contigua_asignar(Disco *d, Archivo *a);
int  enlazada_asignar(Disco *d, Archivo *a);
int  indexada_asignar(Disco *d, Archivo *a);
int  contigua_acceder(Disco *d, Archivo *a, int k, int *fisico);  /* devuelve n.º de accesos */
int  enlazada_acceder(Disco *d, Archivo *a, int k, int *fisico);
int  indexada_acceder(Disco *d, Archivo *a, int k, int *fisico);
void archivo_liberar(Disco *d, Archivo *a);        /* común a los tres */
```

Con esto cada uno trabaja en sus archivos sin pisarse.

## Reparto

### Paso 0: juntos (30 min)
- Acordar `disco.h` (arriba) y las fórmulas de la tabla por mecanismo.
- Primer commit con el esqueleto: `disco.h`, `disco.c` con `disco_crear/destruir/bloques_libres/buscar_libre`, `Makefile`, `.gitignore`, `main.c` vacío. Así el compañero ya puede compilar su parte.

### Parte A: nosotros (yo + Claude): simulación, disco y contigua
Archivos: `main.c`, `disco.c`, `contigua.c`
1. Entrada por teclado con validación; conversión a bytes; argumentos `velocidad` y `semilla`.
2. Ciclo de tiempo: crear cada 2 s; desde los 30 s eliminar y acceder cada 5 s; elegir el mecanismo según la entrada.
3. Lista de archivos vivos (arreglo dinámico), elegir uno al azar para eliminar o acceder (si no hay ninguno, se informa y se sigue).
4. `disco.c`: fragmentación externa (huecos y hueco más grande), `archivo_liberar`, mapa del disco.
5. `contigua.c`: first-fit y acceso directo.
6. Condición de término y estadísticas finales.

### Parte B: compañero: enlazada, indexada y pruebas
Archivos: `enlazada.c`, `indexada.c`, `pruebas/`
1. `enlazada.c`: asignar tomando bloques libres y armando la cadena en `siguiente[]` (datos útiles `B - 4`); acceso recorriendo la cadena y contando accesos.
2. `indexada.c`: asignar bloques de datos + bloques índice enlazados (`B/4 - 1` punteros por índice); acceso recorriendo índices.
3. Casos en `pruebas/` como archivos de entrada (`./simulador 20 42 < pruebas/x.txt`):
   - disco chico (p. ej. 1 MB, bloque 4 KB) para que termine rápido en los tres mecanismos;
   - contigua que termina por **fragmentación externa** con bloques libres disponibles;
   - indexada con archivos que necesitan **más de un bloque índice**;
   - entradas inválidas (negativos, bloque > disco, mín > máx).
4. Script `pruebas/correr_pruebas.sh` que corre todo y revisa fugas (`valgrind` en Linux / `leaks --atExit` en macOS).

### Parte C: juntos al final
1. Integración: compilar sin warnings, correr las pruebas, revisar fugas.
2. Revisar a mano unos accesos (que el bloque físico y la cantidad de accesos calcen con la fórmula).
3. README: compilación, uso, formato de entrada, explicación de cada mecanismo y de cómo medimos fragmentación y accesos.
4. Video (≤ 12 min): una corrida por mecanismo con disco chico y semilla fija; cada uno explica su parte. Guion aprox.: intro y código (2 min), contigua (3), enlazada (3), indexada (3), comparación de estadísticas (1).
5. Repaso cruzado: cada uno le explica su parte al otro (preparación para la oral).

## Flujo de git
- Repo nuevo en GitHub (p. ej. `RoberIbaZ/asignacion-archivos`) con esta carpeta como raíz.
- Ramas `parte-a-simulacion` (nosotros) y `parte-b-mecanismos` (compañero), merge a `main` vía PR.
- Agregar al compañero como colaborador: GitHub → Settings → Collaborators, o `gh api -X PUT repos/RoberIbaZ/asignacion-archivos/collaborators/<usuario>`.
- Commits con nombre propio, sin coautores.

## Puntos abiertos
- ¿El primer acceso cuenta el directorio? Decidimos que no; si el profe lo espera, es sumar 1 en los tres mecanismos.
- Indexada: ¿índices enlazados o restringir el tamaño máximo a un solo bloque índice? Partimos con enlazados (es poco código extra y no limita la entrada).
- Contigua: first-fit vs. best-fit. Partimos con first-fit (lo más simple); best-fit se puede comentar en el video como alternativa.
