#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <semaphore.h>

#define ll unsigned long long int
#define EMPTY_STRING ""
// unsigned char EMPTY_STRING[] = "";

// Determine si el bit especificado es 0, si el bit de índice es 0, el valor GET_BYTE es falso, de lo contrario es verdadero
#define GET_BYTE(value, index) (((value) & (1 << ((index) ^ 7))) != 0)
// Establece el bit especificado en 1
#define SET_BYTE(value, index) ((value) |= (1 << ((index) ^ 7)))
// Establece el bit especificado en 0
#define CLR_BYTE(value, index) ((value) &= (~(1 << ((index) ^ 7))))

// STRUCTS
typedef struct Node
{
    unsigned char byte;
    ll frecuencia;
    struct Node *left, *right;
} Node;

typedef struct
{
    Node **elements;
    int capacity;
    int size;
} PriorityQueue;

typedef struct
{
    unsigned char byte;
    char codigo[100];
} codigoHuffman;

typedef struct
{
    long inicio;
    long fin;
} Bloque;

Bloque *bloques;


// VARIABLES
ll numHilos = 4;

ll frecuenciasBytes[256] = {0};
codigoHuffman tablaCodigos[256];

FILE *inputFilePtr;
char inputFileName[100] = "prueba1.txt";
char archivoComprimido[100] = "archivoComprimido.txt";
char archivoDescomprimido[100] = "archivoDescomprimido";
char *extensionFile;

Node *treeRoot;

//hilos
pthread_t *hilos;
pthread_t *hilos1;

//semaforos
sem_t semEmpty;
sem_t semFull;
sem_t semMutex;

// DATOS ARBOL
int alturaArbol = 0;
int numNodos = 0;
ll totalFrec = 0;
int numHojas = 0;

// 1- FUNCIONES PRIORITY QUEUE DECLARACION
void initializePriorityQueue(PriorityQueue *, int);
int isFull(PriorityQueue *);
int isEmpty(PriorityQueue *);
void swapElements(Node *, Node *);
void enqueue(PriorityQueue *, Node *);
void dequeue(PriorityQueue *);
int peekPos(PriorityQueue *);
Node *peek(PriorityQueue *);
void printPriorityQueue(PriorityQueue *);
void freePriorityQueue(PriorityQueue *);

// 2- FUNCIONES GENERALES DECLARACION
Node *buildNode(unsigned char, ll, Node *, Node *);
void printNode(Node *);
int isLeaf(Node *);
void concatenarStrings(char *, char *, char *);

void *contarFrecuenciasBytes(void *);
void imprimirArrayFrecuencias();
void buildHuffmanTree();
void buildCodeTable(Node *, char *);
void inicializarTabla();
void printCodeTable();
void codificar();
void decodificar();
unsigned char *findCodeTable(int);
void saveCodeTable();

// 3- FUNCIONES DATOS ARBOL
int max(int, int);
int getAlturaArbol();
int getAltura(Node *n);
int getCantNodosArbol();
int getCantNodos(Node *node);
int getCantHojasArbol();
int getCantHojas(Node *node);
ll getTotalFrecuencias();
void saveTreeData();

void crearHilosContadores();
void finalizarHilosContadores();

// 4- MAIN
int main(int argc, char *argv[])
{
    // archivo a comprimir
    // nombre del archivo de salida

    // printf("argc:%d\n",argc);
    if (argc < 3)
    {
        fprintf(stderr, "Uso: %s <numero_de_hilos> <archivo>\n", argv[0]);
        return 1;
    }
    numHilos = atoll(argv[1]);
    if (numHilos < 1)
        numHilos = 1;
    {
        strcpy(inputFileName, argv[2]);
        // printf("entrada:%s\n",inputFileName);
        extensionFile = strrchr(inputFileName, '.'); // extension = extension + 1

        // strcpy(outputFileName, argv[2]);
        if (extensionFile != NULL)
            strcat(archivoDescomprimido, extensionFile);
        // printf("salida:%s\n",archivoDescomprimido);
    }
    
    hilos = (pthread_t *)malloc(numHilos * sizeof(pthread_t));

    sem_init(&semMutex, 0, 1);
    sem_init(&semEmpty, 0, 10);
    sem_init(&semFull, 0, 0);
    
    buildHuffmanTree();

    sem_destroy(&semEmpty);
    sem_destroy(&semFull);
    sem_destroy(&semMutex);

    // Liberar memoria
    free(hilos);
    free(bloques);
    
    printf("FIN\n");
    return 0;
}

// Divide el archivo en tantos bloques como hilos y lanza un hilo por bloque.
void crearHilosContadores()
{
    FILE *f = fopen(inputFileName, "rb");
    if (f == NULL)
    {
        fprintf(stderr, "ERROR: no se pudo abrir el archivo de entrada\n");
        exit(1);
    }
    fseek(f, 0, SEEK_END);
    long tam = ftell(f);
    fclose(f);

    bloques = (Bloque *)malloc(numHilos * sizeof(Bloque));
    long porHilo = tam / (long)numHilos;
    for (ll i = 0; i < numHilos; i++)
    {
        bloques[i].inicio = (long)i * porHilo;
        bloques[i].fin = (i == numHilos - 1) ? tam : (long)(i + 1) * porHilo;
        if (pthread_create(&hilos[i], NULL, &contarFrecuenciasBytes, &bloques[i]) != 0)
        {
            fprintf(stderr, "ERROR: no se pudo crear el hilo lector numero: %lld.\n", i + 1);
            exit(1);
        }
    }
}

void finalizarHilosContadores()
{
    for (ll i = 0; i < numHilos; i++)
    {
        if (pthread_join(hilos[i], NULL) != 0)
        {
            fprintf(stderr, "ERROR: no se pudo finzalizar el hilo lector numero: %lld.\n", i + 1);
            exit(1);
        }
    }
}
// 1= FUNCIONES PRIORITY QUEUE DEFINICION

// 1.1- inicializar cola
void initializePriorityQueue(PriorityQueue *queue, int capacity)
{
    queue->elements = (Node **)malloc(sizeof(Node) * capacity);
    queue->capacity = capacity;
    queue->size = -1;
}

// 1.2 = cola llena
int isFull(PriorityQueue *queue)
{
    return (queue->size == queue->capacity);
}

// 1.3 - cola vacia
int isEmpty(PriorityQueue *queue)
{
    return (queue->size == -1);
}

// 1.4 - Intercambiar elementos
void swapElements(Node *a, Node *b)
{
    Node temp = *a;
    *a = *b;
    *b = temp;
}

// 1.5 = Insertar elemento en la cola
void enqueue(PriorityQueue *queue, Node *newNode)
{
    // cola llena
    if (isFull(queue))
    {
        return;
    }

    queue->size++;
    queue->elements[queue->size] = newNode;
}

// 1.6 = Quitar elemento de la cola
void dequeue(PriorityQueue *queue)
{
    // cola vacia
    if (isEmpty(queue))
    {
        return;
    }

    // posicion con la prioridad mas alta
    int ind = peekPos(queue);

    // reposicionar elementos
    for (int i = ind; i < queue->size; i++)
    {
        queue->elements[i] = queue->elements[i + 1];
    }

    queue->size--;
}

// 1.7 = Obtener posicion elemento con frecuencia mas baja
int peekPos(PriorityQueue *queue)
{
    // cola vacia
    if (isEmpty(queue))
    {
        return -1;
    }

    // solo un elemento en la cola
    else if (queue->size == 0)
    {
        return 0;
    }

    ll highestPriority = queue->elements[0]->frecuencia;
    int index = 0;

    for (int i = 1; i <= queue->size; i++)
    {

        Node *curr = queue->elements[i];

        // prioridad igual pero valor es diferente
        //  if (highestPriority == curr->frecuencia && curr->byte < queue->elements[index]->byte)
        //  {
        //      highestPriority = curr->frecuencia;
        //      index = i;
        //  }

        if (curr->frecuencia < highestPriority)
        {
            highestPriority = curr->frecuencia;
            index = i;
        }
    }

    return index;
}

// 1.8 = Obtener elemento con frecuencia mas baja
Node *peek(PriorityQueue *queue)
{
    int pos = peekPos(queue);
    return queue->elements[pos];
}

// 1.9 = Imprimir cola
void printPriorityQueue(PriorityQueue *queue)
{
    printf("size:%d\n", queue->size);
    printf("COLA DE PRIORIDADES\n");
    printf("[\n");
    for (int i = 0; i <= queue->size; i++)
    {
        printNode(queue->elements[i]);
    }
    printf("]\n\n");
}

// 1.10 - Liberar memoria asignada por la cola
void freePriorityQueue(PriorityQueue *queue)
{
    for (int i = 0; i < queue->size; i++)
    {
        free(queue->elements[i]);
    }
    free(queue->elements);
    queue->capacity = 0;
    queue->size = -1;
}

// 2 - FUNCIONES GENERALES DEFINICION

// 2.1 - Construir nodo a partir de valores
Node *buildNode(unsigned char byte, ll frecuencia, Node *left, Node *right)
{
    Node *n = (Node *)malloc(sizeof(Node));
    n->byte = byte;
    n->frecuencia = frecuencia;
    n->left = left;
    n->right = right;
    return n;
}

// 2.2 - Imprimir datos de un nodo
void printNode(Node *n)
{
    if (n != NULL)
    {
        printf("{");
        printf("Byte:%d - Frecuencia:%lld", n->byte, n->frecuencia);
        printNode(n->left);
        printNode(n->right);
        printf("}");
        printf("\n");
    }
}

// 2.3 = verifica si el nodo es una hoja
int isLeaf(Node *n)
{
    return n->left == NULL && n->right == NULL;
}

// 2.4 = concatenar strings
void concatenarStrings(char *a, char *b, char *c)
{
    strcpy(c, a);
    strcat(c, b);
}

// 2.5 = Leer archivo de entrada y contar las frecuencias con que aparece cada byte
// Cada hilo abre su propio descriptor, cuenta su bloque del archivo en un
// arreglo local y luego suma sus resultados al arreglo global dentro de la
// seccion critica protegida por semMutex.
void *contarFrecuenciasBytes(void *arg)
{
    Bloque *b = (Bloque *)arg;
    ll locales[256] = {0};
    FILE *f = fopen(inputFileName, "rb");
    if (f == NULL)
    {
        fprintf(stderr, "ERROR: no se pudo abrir el archivo de entrada\n");
        exit(1);
    }
    fseek(f, b->inicio, SEEK_SET);
    for (long pos = b->inicio; pos < b->fin; pos++)
    {
        int ch = fgetc(f);
        if (ch == EOF)
            break;
        locales[(unsigned char)ch]++;
    }
    fclose(f);

    sem_wait(&semMutex);
    for (int i = 0; i < 256; i++)
        frecuenciasBytes[i] += locales[i];
    sem_post(&semMutex);
    return NULL;
}

// 2.6 = Mostrar array con las frecuencias de cada byte
void imprimirArrayFrecuencias()
{
    printf("ARRAY DE FRECUENCIAS\n");
    int n = 1;
    for (ll i = 0; i < 256; i++)
    {
        if (frecuenciasBytes[i] != 0)
        {
            printf("%d- %lld:%lld\n", n, i, frecuenciasBytes[i]);
            n++;
        }
    }
    printf("\n\n");
}

// 2.7 = contar frecuencias,construir arbol de huffman,tabla de simbolos,comprimir
void buildHuffmanTree()
{
    // contar frecuencias
    // Crear hilos
    crearHilosContadores();

    // finalizar hilos
    finalizarHilosContadores();


    // imprimirArrayFrecuencias();

    // crear cola de prioridades para almacenar los nodos
    PriorityQueue queue;
    initializePriorityQueue(&queue, 256);

    // crear nodo para cada caracter y ponerlo en la cola
    for (int i = 0; i < 256; i++)
    {
        if (frecuenciasBytes[i] != 0)
        {
            Node *n = buildNode(i, frecuenciasBytes[i], NULL, NULL);
            // printNode(n);
            enqueue(&queue, n);
        }
    }
    // printPriorityQueue(&queue);

    // repetir hasta que solo haya un nodo en la cola
    while (queue.size > 0) // size es el indice del ultimo elemento: 0 = queda un solo nodo
    {
        // Sacar los 2 nodos con la frecuencia mas baja
        Node *left = peek(&queue);
        dequeue(&queue);
        Node *right = peek(&queue);
        dequeue(&queue);

        /* printf("===============================\n");
        printf("left:\n");
        printNode(left);
        printf("\n");
        printf("right:\n");
        printNode(right);
        printf("\n");
        printf("===============================\n"); */

        // Construir nuevo nodo con los 2 nodos como hijos
        // frecuencia del nuevo nodo igual a la suma de los hijos
        ll sum = left->frecuencia + right->frecuencia;
        enqueue(&queue, buildNode('\0', sum, left, right));
    }
    // printPriorityQueue(&queue);

    // referencia a la raiz del arbol
    treeRoot = peek(&queue);

    // construir tabla de codigos
    inicializarTabla();
    buildCodeTable(treeRoot, EMPTY_STRING);

    //printCodeTable();

    // codificar entrada de acuerdo a los codigos generados
    codificar();

    // decodificar archivo comprimido
    decodificar();

    // guardar tabla de codigos en archivo
    saveCodeTable();

    // DATOS ARBOL
    alturaArbol = getAlturaArbol();
    numNodos = getCantNodosArbol();
    numHojas = getCantHojasArbol();
    totalFrec = getTotalFrecuencias();

    // GUARdAR DATOS ARBOL
    saveTreeData();
}

// 2.8 = construir tabla con los codigos de huffman
void buildCodeTable(Node *n, char *str)
{
    if (n == NULL)
    {
        return;
    }

    // nodo hoja
    if (isLeaf(n))
    {
        unsigned char byte = n->byte;
        char *codigo = (str != EMPTY_STRING) ? str : "1";
        tablaCodigos[byte].byte = byte;
        strcpy(tablaCodigos[byte].codigo, codigo);
    }

    char s1[100];
    concatenarStrings(str, "0", s1);
    // concatenarStrings("0",str, s1);
    char s2[100];
    concatenarStrings(str, "1", s2);
    // concatenarStrings("1",str, s2);

    buildCodeTable(n->left, s1);
    buildCodeTable(n->right, s2);
}

// 2.9 - inicializar tabla con el caracter null
void inicializarTabla()
{
    for (int i = 0; i < 256; i++)
    {
        tablaCodigos[i].byte = '\0';
    }
}

// 2.10 = imprimir array con los codigos de huffman
void printCodeTable()
{
    printf("TABLA DE CODIGOS\n");
    printf("[\n");
    for (int i = 0; i < 256; i++)
    {
        if (tablaCodigos[i].byte != '\0')
        {
            printf("{");
            printf("byte:%c", tablaCodigos[i].byte);
            printf(" - ");
            printf("codigo:%s", tablaCodigos[i].codigo);
            printf("}\n");
        }
    }
    printf("]\n\n");
}

// 2.11 = codificar entrada con base a los codigos de huffman
void codificar()
{
    int index = 0;
    unsigned char value;
    // archivo de salida comprimido
    FILE *outFile;
    outFile = fopen(archivoComprimido, "wb");

    // Leer archivo de entrada original
    inputFilePtr = fopen(inputFileName, "rb");

    // remplazar cada byte con su codigo
    int ch;
    while ((ch = fgetc(inputFilePtr)) != EOF)
    {
        char *code = findCodeTable(ch);
        for (int i = 0; code[i]; i++)
        {
            if (code[i] == '0')
            {
                CLR_BYTE(value, index);
            }
            if (code[i] == '1')
            {
                SET_BYTE(value, index);
            }
            if (++index >= 8)
            {
                index = 0;
                // printf("byte:%d\n", value);
                //  fwrite(&value, 1, sizeof(char), outFile);
                //  fprintf(outFile,"%c", value);
                fwrite(&value, sizeof(unsigned char), 1, outFile);
            }
        }
    }

    // cuando no estan los 8 bits
    if (index)
    {
        fwrite(&value, 1, 1, outFile);
    }

    // Cerrar archivos
    fclose(inputFilePtr);
    fclose(outFile);
}

void decodificar()
{
    // Leer archivo
    FILE *inputFile = fopen(archivoComprimido, "rb"); // archivo comprimido
    FILE *outFile = fopen(archivoDescomprimido, "wb"); // archivo de salida descomprimido

    unsigned char byte;
    int pos;
    Node *n = treeRoot;
    ll total = getTotalFrecuencias();
    ll escritos = 0;

    // Caso especial: el archivo tiene un solo byte distinto (la raiz es hoja)
    if (n != NULL && isLeaf(n))
    {
        for (ll i = 0; i < total; i++)
            fwrite(&n->byte, 1, sizeof(unsigned char), outFile);
        fclose(inputFile);
        fclose(outFile);
        return;
    }

    while (fread(&byte, sizeof(unsigned char), 1, inputFile) > 0)
    {
        // printf("byte:%d\n", byte);
        int byteProcessed = 0;
        pos = 0;
        // printf("bits:");
        while (!byteProcessed)
        {

            int bit = GET_BYTE(byte, pos);
            pos++;

            // ir por la izq
            if (bit == 0)
            {
                n = n->left;
            }

            // ir por la der
            if (bit == 1)
            {
                n = n->right;
            }

            // raiz
            if (isLeaf(n))
            {
                if (escritos < total)
                {
                    fwrite(&n->byte, 1, sizeof(unsigned char), outFile);
                    escritos++;
                }
                n = treeRoot;
            }

            // printf("%d", bit);
            if (pos >= 8)
            {
                byteProcessed = 1;
            }
            // printf("\n");
        }
    }
    // Cerrar archivo
    fclose(inputFile);
    fclose(outFile);
}

// 2.12 = buscar codigo de huffman de un byte
unsigned char *findCodeTable(int byte)
{
    for (int i = 0; i < 256; i++)
    {
        if (tablaCodigos[i].byte == byte)
        {
            return tablaCodigos[i].codigo;
        }
    }
    return EMPTY_STRING;
}

// 2.13 = guardar tabla de codigos en un archivo de texto
void saveCodeTable()
{
    // archivo de salida
    FILE *outFile;
    outFile = fopen("tablaCodigos.txt", "w");

    fprintf(outFile, "TABLA DE CODIGOS\n");
    fprintf(outFile, "[\n");
    for (int i = 0; i < 256; i++)
    {
        if (tablaCodigos[i].byte != '\0')
        {
            fprintf(outFile, "{");
            fprintf(outFile, "byte:%d", tablaCodigos[i].byte);
            fprintf(outFile, " - ");
            fprintf(outFile, "codigo:%s", tablaCodigos[i].codigo);
            fprintf(outFile, "}\n");
        }
    }
    fprintf(outFile, "]");

    // Cerrar archivo
    fclose(outFile);
}

// 3- FUNCIONES DATOS ARBOL

// 3.1 - maximo entre 2 numeros
int max(int a, int b)
{
    if (a > b)
    {
        return a;
    }
    else
    {
        return b;
    }
}

// 3.2 - calcular altura del arbol
int getAlturaArbol()
{
    return getAltura(treeRoot);
}

// 3.2 - calcular altura del arbol
int getAltura(Node *node)
{
    if (node == NULL)
    {
        return 0;
    }
    int alturaIzq = getAltura(node->left);
    int alturaDer = getAltura(node->right);
    return (alturaIzq > alturaDer) ? alturaIzq + 1 : alturaDer + 1;
}

// 3.3 - total de nodos
int getCantNodosArbol()
{
    return getCantNodos(treeRoot);
}

// 3.3 - total de nodos
int getCantNodos(Node *node)
{
    if (isLeaf(node))
    {
        return 1;
    }
    else
    {
        int x = 0;
        int y = 0;
        if (node->left != NULL)
        {
            x = getCantNodos(node->left);
        }
        if (node->right != NULL)
        {
            y = getCantNodos(node->right);
        }
        return 1 + x + y;
    }
}

// 3.4 - cantidad de hojas
int getCantHojasArbol()
{
    return getCantHojas(treeRoot);
}

// 3.4 - cantidad de hojas
int getCantHojas(Node *node)
{
    if (node == NULL)
        return 0;
    if (isLeaf(node))
        return 1;
    return getCantHojas(node->left) + getCantHojas(node->right);
}

// 3.5 - total de frecuencias
ll getTotalFrecuencias()
{
    ll frec = 0;
    for (int i = 0; i < 256; i++)
    {
        frec += frecuenciasBytes[i];
    }
    return frec;
}

// 3.6 - guardar datos basicos del arbol
void saveTreeData()
{
    FILE *outputFile;
    outputFile = fopen("datosArbol.txt", "w");

    fprintf(outputFile, "Datos del arbol\n\n");
    fprintf(outputFile, "Altura: %d", alturaArbol);
    fprintf(outputFile, "\n");
    fprintf(outputFile, "Total de Nodos: %d", numNodos);
    fprintf(outputFile, "\n");
    fprintf(outputFile, "Total de Hojas: %d", numHojas);
    fprintf(outputFile, "\n");
    fprintf(outputFile, "Total de Frecuencia: %llu", totalFrec);
    fprintf(outputFile, "\n");

    fclose(outputFile);
}
