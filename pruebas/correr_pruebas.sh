#!/bin/sh
cd "$(dirname "$0")/.." || exit 1
make -s simulador || exit 1

for caso in contigua_chico enlazada_chico indexada_chico indexada_varios_indices; do
    echo "== $caso"
    ./simulador 50 42 < pruebas/$caso.txt | sed -n '/^Fin/p; /creados/p; /Frag. externa final/p; /Accesos simulados/p'
done

echo "== entradas invalidas (cada una debe mostrar un error)"
for entrada in '1\n4\nfoo\n10\n60\n' '1\n2048\ncontigua\n10\n60\n' \
               '1\n4\ncontigua\n60\n10\n' '1\n4\ncontigua\n10\n5000\n' \
               '-3\n' 'hola\n'; do
    printf "%b" "$entrada" | ./simulador 50 1 | tail -1
done
./simulador 0 < /dev/null | tail -1

echo "== fugas de memoria (indexada con varios bloques indice)"
if command -v valgrind > /dev/null; then
    valgrind --leak-check=full ./simulador 50 42 < pruebas/indexada_varios_indices.txt 2>&1 > /dev/null | grep -E 'definitely|ERROR SUMMARY'
elif command -v leaks > /dev/null; then
    leaks --atExit -- ./simulador 50 42 < pruebas/indexada_varios_indices.txt 2>&1 | grep 'leaks for'
else
    echo "no hay valgrind ni leaks"
fi
