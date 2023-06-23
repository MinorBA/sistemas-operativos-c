#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <semaphore.h>

#define NUM_BYTES 100000
#define BUFFER_MAX_SIZE 10
#define ll unsigned long long int

typedef struct
{
    unsigned char arrBytes[NUM_BYTES];
    ll arrSize;
} Array;

// VARIABLES
ll numLectores = 2;
ll numConsumidores = 2;

FILE *filePtr;
ll fileSize = 0;
ll numBytesReaded = 0;
ll numBytesCounted = 0;

// char *fileName = "prueba1.txt";
// char* fileName = "proyecto1Prueba.c";
// char *fileName = "Zergling.jpg";
// char *fileName = "zandronum";
char *fileName = "obsstudio";

Array buffer[BUFFER_MAX_SIZE];
ll bufferSize = -1;

ll numBytesArr[256] = {0};

pthread_t *hilosLectores;
pthread_t *hilosConsumidores;

sem_t semEmpty;
sem_t semFull;
sem_t semMutex;

// FUNCIONES
void crearHilosLectores();
void crearHilosConsumidores();
void finalizarHilosLectores();
void finalizarHilosConsumidores();

void *readBytes(void *);
void *countBytes(void *);
void totalBytes();
void printArrayBytes();

// ordenamiento
void swap(ll *, ll *);
ll partition(ll, ll);
void quicksort(ll, ll);

// MAIN
int main(int argc, char *argv[])
{

    // Recibir numero de hilos lectores, consumidores, nombre del archivo
    if (argc >= 2)
    {
        numLectores = atoi(argv[1]);
        numConsumidores = atoi(argv[2]);
        fileName = argv[3];
    }

    // printf("lectores:%lld\n", numLectores);
    // printf("consumidores:%lld\n", numConsumidores);
    // printf("filename:%s\n", fileName);

    // Iniclizar arrays de hilos
    hilosLectores = (pthread_t *)malloc(numLectores * sizeof(pthread_t));
    hilosConsumidores = (pthread_t *)malloc(numConsumidores * sizeof(pthread_t));

    // Leer archivo y obtener tamaño
    filePtr = fopen(fileName, "rb");
    if (filePtr == NULL)
    {
        fprintf(stderr, "ERROR: no se pudo abrir el archivo\n");
        exit(1);
    }
    fseek(filePtr, 0, SEEK_END);
    fileSize = ftell(filePtr);
    rewind(filePtr);

    // printf("longitud del archivo:%lld \n\n", fileSize);

    // inicializar semaforos
    sem_init(&semMutex, 0, 1);
    sem_init(&semEmpty, 0, BUFFER_MAX_SIZE);
    sem_init(&semFull, 0, 0);

    // Crear hilos
    crearHilosLectores();
    crearHilosConsumidores();

    // finalizar hilos
    finalizarHilosLectores();
    finalizarHilosConsumidores();

    // Mostrar resultados
    // quicksort(0, 255);
    // totalBytes();
    printArrayBytes();

    // Destruir semaforos
    sem_destroy(&semEmpty);
    sem_destroy(&semFull);
    sem_destroy(&semMutex);

    // Liberar memoria
    free(hilosLectores);
    free(hilosConsumidores);

    // Cerrar archivo
    fclose(filePtr);
    return 0;
}

void crearHilosLectores()
{
    for (ll i = 0; i < numLectores; i++)
    {
        if (pthread_create(&hilosLectores[i], NULL, &readBytes, &i) != 0)
        {
            fprintf(stderr, "ERROR: no se pudo crear el hilo lector numero: %lld.\n", i + 1);
            exit(1);
        }
    }
}

void crearHilosConsumidores()
{
    for (ll i = 0; i < numConsumidores; i++)
    {
        if (pthread_create(&hilosConsumidores[i], NULL, &countBytes, &i) != 0)
        {
            fprintf(stderr, "ERROR: no se pudo crear el hilo consumidor numero: %lld.\n", i + 1);
            exit(1);
        }
    }
}

void finalizarHilosLectores()
{
    for (ll i = 0; i < numLectores; i++)
    {
        if (pthread_join(hilosLectores[i], NULL) != 0)
        {
            fprintf(stderr, "ERROR: no se pudo finzalizar el hilo lector numero: %lld.\n", i + 1);
            exit(1);
        }
    }
}

void finalizarHilosConsumidores()
{
    for (ll i = 0; i < numConsumidores; i++)
    {
        if (pthread_join(hilosConsumidores[i], NULL) != 0)
        {
            fprintf(stderr, "ERROR: no se pudo finzalizar el hilo consumidor numero: %lld.\n", i + 1);
            exit(1);
        }
    }
}

// Leer bytes del archivo
void *readBytes(void *args)
{
    int num = *((int *)args);

    while (1)
    {
        char rBuffer[NUM_BYTES];
        ll rSize = fread(rBuffer, 1, NUM_BYTES, filePtr);

        sem_wait(&semEmpty);
        sem_wait(&semMutex);

        // liberar otro hilo lector
        if (numBytesReaded == fileSize)
        {
            sem_post(&semMutex);
            sem_post(&semEmpty);
            break;
        }

        bufferSize++;
        memcpy(buffer[bufferSize].arrBytes, rBuffer, rSize);
        buffer[bufferSize].arrSize = rSize;
        numBytesReaded += rSize;

        sem_post(&semMutex);
        sem_post(&semFull);

        // se llego al final del proceso de lectura
        // liberar otro hilo lector
        if (numBytesReaded == fileSize)
        {
            sem_post(&semEmpty);
            break;
        }
    }
    // printf("hilo lec:%d finalizo\n", num);
    pthread_exit(0);
}

// Contar numero de veces que aparece cada byte
void *countBytes(void *args)
{

    int num = *((int *)args);
    while (1)
    {
        sem_wait(&semFull);
        sem_wait(&semMutex);

        // liberar otro hilo consumidor
        if (numBytesCounted == fileSize)
        {
            sem_post(&semMutex);
            sem_post(&semFull);
            break;
        }

        Array currArray = buffer[bufferSize];
        numBytesCounted += currArray.arrSize;
        bufferSize--;

        for (ll i = 0; i < currArray.arrSize; i++)
        {
            ll byte = currArray.arrBytes[i];
            numBytesArr[byte]++;
        }

        sem_post(&semMutex);
        sem_post(&semEmpty);

        // se llego al final del proceso de contar
        // liberar otro hilo consumidor
        if (numBytesCounted == fileSize)
        {
            sem_post(&semFull);
            break;
        }
    }
    // printf("hilo con:%d finalizo\n",num);
    pthread_exit(0);
}

void totalBytes()
{
    ll sum = 0;
    printf("bytes readed:%lld\n", numBytesReaded);
    printf("bytes counted:%lld\n", numBytesCounted);
    for (ll i = 0; i < 256; i++)
    {
        sum += numBytesArr[i];
    }
    printf("total bytes:%lld\n", sum);
}

// Imprimir array de bytes
void printArrayBytes()
{
    printf("\nSALIDA\n");
    for (int i = 0; i < 256; i++)
    {
        if (numBytesArr[i] != 0)
            printf("%d aparece %u veces\n", i, numBytesArr[i]);
    }
    printf("\n");
}

// Intercambiar elementos
void swap(ll *a, ll *b)
{
    ll temp = *a;
    *a = *b;
    *b = temp;
}

// dividir array usando ultimo elemento como pivote
ll partition(ll low, ll high)
{
    ll pivot = numBytesArr[low];
    ll i = (low + 1);

    for (ll j = low + 1; j <= high; j++)
    {
        if (numBytesArr[j] > pivot)
        {
            swap(&numBytesArr[i], &numBytesArr[j]);
            i++;
        }
    }
    swap(&numBytesArr[low], &numBytesArr[i - 1]);
    return (i - 1);
}

// Function to implement Quick Sort
void quicksort(ll low, ll high)
{
    if (low < high)
    {
        ll pi = partition(low, high);
        quicksort(low, pi - 1);
        quicksort(pi + 1, high);
    }
}