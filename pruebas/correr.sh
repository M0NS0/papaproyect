#!/bin/bash
# Compila el motor con detectores de memoria y pasa todas las pruebas, en paralelo.
#   pruebas/correr.sh [segundos de bombardeo, 20 por defecto]
set -e
cd "$(dirname "$0")/.."
SEG=${1:-20}
D=${TMPDIR:-/tmp}/demiurgo-pruebas
mkdir -p "$D"
rm -f "$D"/*.o
BANDERAS="-std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=undefined"
for f in motor/src/*.cpp pruebas/pruebas.cpp; do
  o="$D/$(basename "$f" .cpp).o"
  g++ $BANDERAS -c "$f" -o "$o" &
done
wait
g++ $BANDERAS "$D"/*.o -o "$D/pruebas"

fallo=0
lanza() { "$D/pruebas" "$@" > "$D/salida-$1-$2.txt" 2>&1 || echo "$1 $2" >> "$D/fallos.txt"; }
rm -f "$D"/salida-*.txt "$D/fallos.txt"
for p in 0 1 2 3; do lanza todo $p 4 & done
wait
# Los ejemplos de la guía se prueban igual que los universos: la IA los toma por modelo.
rm -rf "$D/guia"; mkdir -p "$D/guia"
awk -v d="$D/guia" '/^```genesis/{f = sprintf("%s/ejemplo%d.gen", d, ++n); next} /^```/{f = ""} f{print > f}' docs/GENESIS.md
U=(universos/*.gen "$D"/guia/*.gen)
for p in 0 1 2 3; do
  M=()
  for ((k = p; k < ${#U[@]}; k += 4)); do M+=("${U[k]}"); done
  ((${#M[@]})) && { "$D/pruebas" universos "${M[@]}" > "$D/salida-universos-$p.txt" 2>&1 || echo "universos $p" >> "$D/fallos.txt"; } &
done
wait
for p in 1 2 3 4; do lanza bombardeo $p "$SEG" universos/*.gen & done
wait
# Dos núcleos: uno pinta mientras el otro calcula. Sin detectores, que con ellos no se cruzan.
g++ -std=c++17 -O2 -pthread -Imotor/src pruebas/hilos.cpp motor/src/*.cpp -o "$D/hilos"
for p in 1 2; do { "$D/hilos" $p 6 > "$D/salida-hilos-$p.txt" 2>&1 || echo "hilos $p" >> "$D/fallos.txt"; } & done
wait
cat "$D"/salida-*.txt
if [ -e "$D/fallos.txt" ]; then echo "HAY FALLOS EN: $(tr '\n' ';' < "$D/fallos.txt")"; exit 1; fi
echo "TODO BIEN"
