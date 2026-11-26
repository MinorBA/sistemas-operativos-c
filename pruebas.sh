#!/usr/bin/env bash
# Comprime y descomprime varios archivos con distinta cantidad de hilos
# y verifica que el archivo recuperado sea identico al original.
set -e
BIN="$(pwd)/huffman/huffman"
TMP=$(mktemp -d); cd "$TMP"
cp "$OLDPWD/huffman/ejemplos/prueba1.txt" texto.txt
head -c 1000000 /dev/urandom > binario.dat
printf 'aaaaaaaa' > un_simbolo.txt
fallos=0
for f in texto.txt binario.dat un_simbolo.txt; do
  for h in 1 4 16; do
    rm -f archivoDescomprimido*
    "$BIN" "$h" "$f" > /dev/null
    if cmp -s "$f" "archivoDescomprimido.${f##*.}"; then echo "OK    $f ($h hilos)"; else echo "FALLA $f ($h hilos)"; fallos=1; fi
  done
done
rm -rf "$TMP"; exit $fallos
