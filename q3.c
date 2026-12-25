#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include <pthread.h>

#define MIN_DIM 100
#define MAX_DIM 100
#define MIN_VALUE 1
#define MAX_VALUE 9
#define WORKER_THREADS 4

typedef struct
{
    int rows;
    int cols;
    int **data;
} Matrix;

int randomInRange(int min, int max);
Matrix createMatrix(int rows, int cols);
void fillRandom(Matrix matrix);
void printMatrix(char name[], Matrix matrix);
Matrix multiplyMatrices(Matrix A, Matrix B);
Matrix transposeMatrix(Matrix A);
double calculateAverage(Matrix A);
double elapsedTime(struct timeval start, struct timeval end);
void freeMatrix(Matrix matrix);
void printProgress(char task[], int completed, int total, int *lastProgress);

void *multiplicationThread(void *arg);
void *transposeThread(void *arg);
void *averageThread(void *arg);
void *multiplyWorkerThread(void *arg);
void *averageWorkerThread(void *arg);

Matrix A;
Matrix B;

Matrix C;
Matrix AT;

double averageA;
double multiplicationTime;
double transposeTime;
double averageTime;

Matrix finalMatrix;

double workerTime[WORKER_THREADS];
double partialSum[WORKER_THREADS];
int partialCount[WORKER_THREADS];
double averageWorkerTime[WORKER_THREADS];

int activeWorkers;

int main()
{
    srand(time(NULL));

    int rowsA = randomInRange(MIN_DIM, MAX_DIM);
    int colsA = randomInRange(MIN_DIM, MAX_DIM);
    int rowsB = colsA;
    int colsB = randomInRange(MIN_DIM, MAX_DIM);

    A = createMatrix(rowsA, colsA);
    B = createMatrix(rowsB, colsB);

    fillRandom(A);
    fillRandom(B);

    printf("\n========================================\n");
    printf("MULTITHREADED MATRIX MANIPULATION\n");
    printf("========================================\n\n");

    printMatrix("Matrix A", A);
    printMatrix("Matrix B", B);

    printf("\n========================================\n");
    printf("Q3 USING THREADS\n");
    printf("========================================\n");

    pthread_t thread1;
    pthread_t thread2;
    pthread_t thread3;

    struct timeval overallStart;
    struct timeval overallEnd;

    gettimeofday(&overallStart, NULL);

    pthread_create(&thread1, NULL, multiplicationThread, NULL);
    pthread_create(&thread2, NULL, transposeThread, NULL);
    pthread_create(&thread3, NULL, averageThread, NULL);

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);
    pthread_join(thread3, NULL);

    gettimeofday(&overallEnd, NULL);

    double overallTime = elapsedTime(overallStart, overallEnd);

    printf("\n========================================\n");
    printf("All Q3 threads completed.\n");
    printf("Overall Multi-Thread Time: %.6f seconds\n", overallTime);
    printf("========================================\n");

    printf("\n========================================\n");
    printf("Q4(a) USING THREADS\n");
    printf("========================================\n");

    finalMatrix = createMatrix(A.rows, B.cols);

    activeWorkers = WORKER_THREADS;

    if(activeWorkers > A.rows)
    {
        activeWorkers = A.rows;
    }

    if(activeWorkers < 1)
    {
        activeWorkers = 1;
    }

    pthread_t workers[WORKER_THREADS];
    int workerID[WORKER_THREADS];

    for(int i = 0; i < activeWorkers; i++)
    {
        workerID[i] = i;
        pthread_create(&workers[i], NULL, multiplyWorkerThread, &workerID[i]);
    }

    for(int i = 0; i < activeWorkers; i++)
    {
        pthread_join(workers[i], NULL);

        int startRow = (i * A.rows) / activeWorkers;
        int endRow = ((i + 1) * A.rows) / activeWorkers;

        printf("Controller received rows %d to %d, time = %.6f seconds\n", startRow, endRow - 1, workerTime[i]);
    }

    printMatrix("Final Multiplication Matrix", finalMatrix);

    printf("\n----------------------------------------\n");
    printf("AVERAGE USING DIFFERENT THREADS\n");
    printf("----------------------------------------\n");

    pthread_t averageWorkers[WORKER_THREADS];

    for(int i = 0; i < activeWorkers; i++)
    {
        pthread_create(&averageWorkers[i], NULL, averageWorkerThread, &workerID[i]);
    }

    double totalSum = 0;
    int totalCount = 0;

    for(int i = 0; i < activeWorkers; i++)
    {
        pthread_join(averageWorkers[i], NULL);

        printf("Controller received partial sum %.0f, count %d, time = %.6f seconds\n", partialSum[i], partialCount[i], averageWorkerTime[i]);

        totalSum = totalSum + partialSum[i];
        totalCount = totalCount + partialCount[i];
    }

    double finalAverage = totalSum / totalCount;

    printf("\nFinal Average of Matrix A = %.3f\n", finalAverage);

    freeMatrix(C);
    freeMatrix(AT);
    freeMatrix(finalMatrix);
    freeMatrix(A);
    freeMatrix(B);

    return 0;
}

void *multiplicationThread(void *arg)
{
    struct timeval start;
    struct timeval end;

    printf("\n----------------------------------------\n");
    printf("Thread - Matrix Multiplication\n");
    printf("----------------------------------------\n");

    gettimeofday(&start, NULL);

    C = multiplyMatrices(A, B);

    gettimeofday(&end, NULL);

    multiplicationTime = elapsedTime(start, end);

    printMatrix("Multiplication Result C = A x B", C);

    printf("Multiplication Time: %.6f seconds\n", multiplicationTime);

    return NULL;
}

void *transposeThread(void *arg)
{
    struct timeval start;
    struct timeval end;

    printf("\n----------------------------------------\n");
    printf("Thread - Matrix Transposition\n");
    printf("----------------------------------------\n");

    gettimeofday(&start, NULL);

    AT = transposeMatrix(A);

    gettimeofday(&end, NULL);

    transposeTime = elapsedTime(start, end);

    printMatrix("Transpose of Matrix A", AT);

    printf("Transpose Time: %.6f seconds\n", transposeTime);

    return NULL;
}

void *averageThread(void *arg)
{
    struct timeval start;
    struct timeval end;

    printf("\n----------------------------------------\n");
    printf("Thread - Matrix Average\n");
    printf("----------------------------------------\n");

    gettimeofday(&start, NULL);

    averageA = calculateAverage(A);

    gettimeofday(&end, NULL);

    averageTime = elapsedTime(start, end);

    printf("Average of Matrix A = %.3f\n", averageA);
    printf("Average Time: %.6f seconds\n", averageTime);

    return NULL;
}

void *multiplyWorkerThread(void *arg)
{
    int id = *(int *)arg;

    int startRow = (id * A.rows) / activeWorkers;
    int endRow = ((id + 1) * A.rows) / activeWorkers;

    struct timeval start;
    struct timeval end;

    gettimeofday(&start, NULL);

    for(int i = startRow; i < endRow; i++)
    {
        for(int j = 0; j < B.cols; j++)
        {
            finalMatrix.data[i][j] = 0;

            for(int k = 0; k < A.cols; k++)
            {
                finalMatrix.data[i][j] = finalMatrix.data[i][j] + A.data[i][k] * B.data[k][j];
            }
        }
    }

    gettimeofday(&end, NULL);

    workerTime[id] = elapsedTime(start, end);

    return NULL;
}

void *averageWorkerThread(void *arg)
{
    int id = *(int *)arg;

    int startRow = (id * A.rows) / activeWorkers;
    int endRow = ((id + 1) * A.rows) / activeWorkers;

    struct timeval start;
    struct timeval end;

    partialSum[id] = 0;
    partialCount[id] = 0;

    gettimeofday(&start, NULL);

    for(int i = startRow; i < endRow; i++)
    {
        for(int j = 0; j < A.cols; j++)
        {
            partialSum[id] = partialSum[id] + A.data[i][j];
            partialCount[id]++;
        }
    }

    gettimeofday(&end, NULL);

    averageWorkerTime[id] = elapsedTime(start, end);

    return NULL;
}

int randomInRange(int min, int max)
{
    return (rand() % (max - min + 1)) + min;
}

Matrix createMatrix(int rows, int cols)
{
    Matrix matrix;

    matrix.rows = rows;
    matrix.cols = cols;

    matrix.data = malloc(rows * sizeof(int *));

    if(matrix.data == NULL)
    {
        printf("Memory allocation failed.\n");
        exit(1);
    }

    for(int i = 0; i < rows; i++)
    {
        matrix.data[i] = malloc(cols * sizeof(int));

        if(matrix.data[i] == NULL)
        {
            printf("Memory allocation failed.\n");
            exit(1);
        }
    }

    return matrix;
}

void fillRandom(Matrix matrix)
{
    for(int i = 0; i < matrix.rows; i++)
    {
        for(int j = 0; j < matrix.cols; j++)
        {
            matrix.data[i][j] = randomInRange(MIN_VALUE, MAX_VALUE);
        }
    }
}

void printMatrix(char name[], Matrix matrix)
{
    printf("%s (%d x %d):\n", name, matrix.rows, matrix.cols);

    if(matrix.rows > 10 || matrix.cols > 10)
    {
        printf("Matrix is too large to display.\n\n");
        return;
    }

    for(int i = 0; i < matrix.rows; i++)
    {
        for(int j = 0; j < matrix.cols; j++)
        {
            printf("%5d", matrix.data[i][j]);
        }

        printf("\n");
    }

    printf("\n");
}

void printProgress(char task[], int completed, int total, int *lastProgress)
{
    int progress = (completed * 100) / total;

    if(progress >= *lastProgress + 10 || progress == 100)
    {
        printf("%s Progress: %d%%\n", task, progress);
        *lastProgress = progress;
    }
}

Matrix multiplyMatrices(Matrix A, Matrix B)
{
    if(A.cols != B.rows)
    {
        printf("Matrices cannot be multiplied.\n");
        exit(1);
    }

    Matrix C = createMatrix(A.rows, B.cols);

    int lastProgress = 0;

    printf("Multiplication Progress: 0%%\n");

    for(int i = 0; i < A.rows; i++)
    {
        for(int j = 0; j < B.cols; j++)
        {
            C.data[i][j] = 0;

            for(int k = 0; k < A.cols; k++)
            {
                C.data[i][j] = C.data[i][j] + A.data[i][k] * B.data[k][j];
            }
        }

        printProgress("Multiplication", i + 1, A.rows, &lastProgress);
    }

    return C;
}

Matrix transposeMatrix(Matrix A)
{
    Matrix AT = createMatrix(A.cols, A.rows);

    int lastProgress = 0;

    printf("Transpose Progress: 0%%\n");

    for(int i = 0; i < A.rows; i++)
    {
        for(int j = 0; j < A.cols; j++)
        {
            AT.data[j][i] = A.data[i][j];
        }

        printProgress("Transpose", i + 1, A.rows, &lastProgress);
    }

    return AT;
}

double calculateAverage(Matrix A)
{
    double sum = 0;

    int lastProgress = 0;

    printf("Average Progress: 0%%\n");

    for(int i = 0; i < A.rows; i++)
    {
        for(int j = 0; j < A.cols; j++)
        {
            sum = sum + A.data[i][j];
        }

        printProgress("Average", i + 1, A.rows, &lastProgress);
    }

    return sum / (A.rows * A.cols);
}

double elapsedTime(struct timeval start, struct timeval end)
{
    return (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;
}

void freeMatrix(Matrix matrix)
{
    for(int i = 0; i < matrix.rows; i++)
    {
        free(matrix.data[i]);
    }

    free(matrix.data);
}
