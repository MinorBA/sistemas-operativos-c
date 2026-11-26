CC=gcc
CFLAGS=-O2 -Wall -pthread

all: huffman/huffman contador-bytes/contador_bytes

huffman/huffman: huffman/huffman.c
	$(CC) $(CFLAGS) $< -o $@

contador-bytes/contador_bytes: contador-bytes/contador_bytes.c
	$(CC) $(CFLAGS) $< -o $@

test: huffman/huffman
	./pruebas.sh

clean:
	rm -f huffman/huffman contador-bytes/contador_bytes

.PHONY: all test clean
