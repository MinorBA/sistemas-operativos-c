# Sistemas Operativos en C: compresor Huffman concurrente y productor-consumidor

Dos programas en **C** que usan **hilos POSIX (pthreads)**, **semáforos** y manejo de archivos a nivel de bytes. Se desarrollaron en el curso EIF-212 Sistemas Operativos de la Universidad Nacional de Costa Rica (I ciclo de 2023).

| Programa | Qué hace |
|----------|----------|
| [`huffman/`](huffman) | **Compresor y descompresor de archivos con codificación Huffman.** Cuenta la frecuencia de los bytes **en paralelo** con varios hilos, construye el árbol de Huffman, comprime bit a bit y descomprime el resultado. Funciona con cualquier tipo de archivo, sea de texto o binario. |
| [`contador-bytes/`](contador-bytes) | **Modelo productor-consumidor.** Unos hilos lectores llenan un buffer acotado con bloques del archivo y otros hilos consumidores cuentan los bytes. Se sincronizan con tres semáforos (`mutex`, `full` y `empty`). |

## Compresor Huffman

### Cómo funciona

1. **Conteo concurrente:** el archivo se divide en tantos bloques como hilos. Cada hilo cuenta su bloque en un arreglo local y al final suma sus resultados al arreglo global, dentro de una sección crítica protegida por un semáforo.
2. **Árbol de Huffman:** se construye con una cola de prioridad propia, uniendo siempre los dos nodos con menor frecuencia.
3. **Tabla de códigos:** se recorre el árbol para asignar a cada byte su código binario.
4. **Compresión:** cada byte se reemplaza por su código y los bits se empaquetan con operaciones a nivel de bits (`SET_BYTE` y `CLR_BYTE`).
5. **Descompresión:** se recorre el árbol bit a bit hasta recuperar exactamente la cantidad original de bytes.

### Uso

```bash
make
./huffman/huffman <numero_de_hilos> <archivo>
# Ejemplo:
./huffman/huffman 4 huffman/ejemplos/prueba1.txt
```

El programa genera estos archivos:

| Archivo | Contenido |
|---------|-----------|
| `archivoComprimido.txt` | El archivo comprimido |
| `archivoDescomprimido.<ext>` | El archivo recuperado |
| `tablaCodigos.txt` | Tabla de códigos Huffman, legible por una persona |
| `datosArbol.txt` | Altura, nodos, hojas y frecuencia total del árbol |

### Resultados

| Archivo | Tamaño original | Comprimido | Proporción |
|---------|----------------:|-----------:|-----------:|
| Texto de ejemplo (`prueba1.txt`) | 3 356 B | 1 803 B | 54 % |
| Texto de 2,8 MB | 2 851 555 B | 1 413 173 B | 50 % |
| Binario aleatorio de 2 MB | 2 000 000 B | 2 000 000 B | 100 % (lo esperado: los datos aleatorios no se pueden comprimir) |

### Pruebas

```bash
make test
```

`pruebas.sh` comprime y descomprime texto, datos binarios y un archivo de un solo símbolo, con 1, 4 y 16 hilos, y verifica que el archivo recuperado sea **idéntico byte a byte** al original.

### Correcciones de 2026

La versión entregada en 2023 se conserva en `huffman/original/proyecto2_2023.c`. Al revisarla para el portafolio corregí estos errores:

- **Interbloqueo (deadlock) en el conteo con hilos:** los hilos compartían un solo `FILE*`, usaban un contador sin inicializar y esperaban un semáforo que ningún consumidor liberaba. Ahora cada hilo procesa su propio bloque del archivo.
- **Índice negativo:** se usaba `char` como índice del arreglo de frecuencias, lo que fallaba con bytes mayores que 127. Ahora se usa `unsigned char`.
- **Bits de relleno:** el último byte comprimido generaba caracteres de más al descomprimir. Ahora se escriben exactamente los bytes originales.
- **Archivos con un solo símbolo** (por ejemplo, `aaaa`): antes el programa se caía.
- **Conteo de hojas del árbol:** la función no devolvía un valor.
- **Argumentos:** ahora se valida la entrada y se indica el número de hilos por línea de comandos.

## Contador de bytes (productor-consumidor)

```bash
./contador-bytes/contador_bytes <hilos_lectores> <hilos_consumidores> <archivo>
```

Muestra cuántas veces aparece cada byte en el archivo. Al comparar distintas cantidades de hilos se observó que agregar más hilos no reduce mucho el tiempo, porque todos compiten por el mismo buffer compartido.

## Equipo

- Minor Brenes Aguilar – [@MinorBA](https://github.com/MinorBA)
- Fernando Sánchez Monge
- Alejandro Vargas Vargas
