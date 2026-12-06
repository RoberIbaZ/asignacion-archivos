# Simulador de asignacion de archivos en disco

Simula como un sistema operativo reparte los bloques de un disco entre archivos
usando asignacion **contigua**, **enlazada** o **indexada**. Los archivos no se
crean de verdad: el disco es un arreglo de bloques y cada archivo guarda la
lista de bloques que ocupa.

## Compilar

```
make            # ./simulador
make clean
```

Flags: `gcc -Wall -Wextra -std=c17`.

## Uso

```
./simulador [velocidad] [semilla]
```

- `velocidad`: opcional, entero >= 1. Con `10` la simulacion corre 10 veces mas
  rapido. Por defecto 1 (tiempo real).
- `semilla`: opcional. Con la misma semilla y la misma entrada la corrida se
  repite igual. Por defecto se usa la hora actual.

El programa pide por teclado, en este orden:

1. Tamano del disco en MB.
2. Tamano de bloque en KB.
3. Mecanismo: `contigua`, `enlazada` o `indexada` (o `1`, `2`, `3`).
4. Tamano minimo de archivo en KB.
5. Tamano maximo de archivo en KB.

Todos deben ser enteros positivos, el bloque no puede ser mas grande que el
disco, el minimo no puede superar al maximo y el maximo no puede superar al
disco. Si algo no cumple, el programa muestra el error y termina.

Como la entrada se lee de stdin, tambien se puede pasar un archivo:

```
printf '1\n4\ncontigua\n10\n60\n' | ./simulador 20 42
./simulador 20 42 < pruebas/caso.txt
```

## Como funciona

El programa es un solo hilo con un ciclo que avanza un segundo por vuelta:

- **Cada 2 s** crea un archivo de tamano aleatorio (en bytes) dentro del rango
  y le asigna bloques segun el mecanismo.
- **Desde los 30 s, cada 5 s**:
  - elimina un archivo aleatorio y libera sus bloques;
  - accede a un byte aleatorio de un archivo aleatorio y muestra el bloque
    logico, el bloque fisico y cuantos accesos a disco hicieron falta.
- La simulacion **termina** cuando un archivo nuevo no cabe. En contigua puede
  pasar aunque queden bloques libres, si ningun hueco es lo bastante grande
  (fragmentacion externa). Al terminar se muestran las estadisticas.

Despues de cada evento se imprime cuantos bloques hay usados y la
fragmentacion externa. Si el disco tiene 128 bloques o menos tambien se dibuja
el mapa: `.` es un bloque libre y cada letra es un archivo (id modulo 26).

### Estructuras

- `Disco`: `dueno[i]` dice de que archivo es el bloque `i` (`-1` si esta
  libre) y `siguiente[i]` guarda el puntero al siguiente bloque (enlazada y
  cadena de bloques indice).
- `Archivo`: id, tamano en bytes, sus bloques de datos en orden logico y sus
  bloques indice. Con esto se sabe en todo momento que bloques usa cada
  archivo.

Un puntero ocupa 4 bytes (un numero de bloque). El directorio esta en memoria,
asi que leerlo no se cuenta como acceso: solo cuentan las lecturas de bloques.

### Contigua

- Busca con **first-fit** el primer hueco de `ceil(tam / B)` bloques seguidos.
- No usa punteros ni bloques extra.
- El bloque logico `k` esta en `inicio + k`: **1 acceso**.
- Es el unico mecanismo donde la fragmentacion externa impide asignar.

### Enlazada

- Toma los primeros `ceil(tam / (B - 4))` bloques libres que encuentra,
  esten donde esten. Cada bloque guarda 4 bytes de puntero al siguiente, asi
  que solo `B - 4` bytes son datos.
- La cadena se guarda en `siguiente[]`; el ultimo bloque apunta a `-1`.
- Para llegar al bloque logico `k` hay que leer el primero y seguir `k`
  punteros: **k + 1 accesos**.
- Termina solo cuando no quedan bloques libres suficientes.

### Indexada

- Usa `ceil(tam / B)` bloques de datos mas los bloques indice necesarios.
- Un bloque indice guarda `B/4` punteros: `B/4 - 1` apuntan a bloques de
  datos y el ultimo al siguiente bloque indice (indices enlazados), asi que no
  hay tamano maximo de archivo. Bloques indice: `ceil(datos / (B/4 - 1))`.
- Para llegar al bloque logico `k` se leen `k / (B/4 - 1) + 1` bloques indice
  y despues el bloque de datos: **k / (B/4 - 1) + 2 accesos**.
- Termina solo cuando no quedan bloques libres suficientes.

## Fragmentacion y estadisticas

- **Fragmentacion externa** = `1 - (hueco libre mas grande / bloques libres)`.
  Vale 0 cuando todo el espacio libre esta junto y se acerca a 1 cuando esta
  repartido en muchos huecos chicos. Se calcula despues de cada evento y se
  guarda el promedio y el maximo. En enlazada e indexada se muestra igual, pero
  no impide asignar, porque cualquier bloque libre sirve.
- **Fragmentacion interna**: bytes que sobran en el ultimo bloque de cada
  archivo.

Al terminar se muestra: tiempo simulado, motivo de termino, bloques usados,
datos guardados, espacio de punteros y bloques indice, fragmentacion interna,
archivos creados, eliminados y en disco, fragmentacion externa final, promedio
y maxima, y el promedio de accesos por bloque.

## Archivos

| archivo | contenido |
|---|---|
| `main.c` | entrada, ciclo de tiempo, eventos, termino y estadisticas |
| `disco.h` / `disco.c` | estructuras, bloques libres, fragmentacion, mapa, liberar archivos |
| `contigua.c` | asignacion y acceso contiguo |
| `enlazada.c` | asignacion y acceso enlazado |
| `indexada.c` | asignacion y acceso indexado |

## Pruebas

```
make test
```

Corre `pruebas/correr_pruebas.sh`, que usa los archivos de entrada de
`pruebas/` con semilla 42:

| archivo | que prueba |
|---|---|
| `contigua_chico.txt` | disco de 1 MB; termina por fragmentacion externa con bloques libres |
| `enlazada_chico.txt` | disco de 1 MB; termina por falta de espacio |
| `indexada_chico.txt` | disco de 1 MB con bloques de 4 KB |
| `indexada_varios_indices.txt` | bloques de 1 KB y archivos de hasta 600 KB: varios bloques indice por archivo |

Tambien prueba entradas invalidas y revisa fugas de memoria con valgrind en
Linux o `leaks` en macOS.
