#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include <unistd.h>
#include <sys/wait.h>

#define MIN_DIM 100
#define MAX_DIM 100
#define MIN_VALUE 1
#define MAX_VALUE 9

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

int main()
{
    srand(time(NULL));

    int rowsA = randomInRange(MIN_DIM, MAX_DIM);
    int colsA = randomInRange(MIN_DIM, MAX_DIM);
    int rowsB = colsA;
    int colsB = randomInRange(MIN_DIM, MAX_DIM);

    Matrix A = createMatrix(rowsA, colsA);
    Matrix B = createMatrix(rowsB, colsB);

    fillRandom(A);
    fillRandom(B);

    printf("\n========================================\n");
    printf("MULTI-PROCESS MATRIX MANIPULATION\n");
    printf("========================================\n\n");

    printf("Parent PID: %d\n\n", getpid());

    printMatrix("Matrix A", A);
    printMatrix("Matrix B", B);

    fflush(stdout);

    struct timeval overallStart;
    struct timeval overallEnd;

    gettimeofday(&overallStart, NULL);

    pid_t child1 = fork();

    if(child1 < 0)
    {
        printf("Failed to create multiplication process.\n");
        return 1;
    }

    if(child1 == 0)
    {
        struct timeval start;
        struct timeval end;

        printf("\n----------------------------------------\n");
        printf("Child PID %d - Matrix Multiplication\n", getpid());
        printf("----------------------------------------\n");

        gettimeofday(&start, NULL);

        Matrix C = multiplyMatrices(A, B);

        gettimeofday(&end, NULL);

        double multiplicationTime = elapsedTime(start, end);

        printMatrix("Multiplication Result C = A x B", C);

        printf("Child PID %d - Multiplication Time: %.6f seconds\n", getpid(), multiplicationTime);

        freeMatrix(C);
        freeMatrix(A);
        freeMatrix(B);

        exit(0);
    }

    pid_t child2 = fork();

    if(child2 < 0)
    {
        printf("Failed to create transpose process.\n");
        return 1;
    }

    if(child2 == 0)
    {
        struct timeval start;
        struct timeval end;

        printf("\n----------------------------------------\n");
        printf("Child PID %d - Matrix Transposition\n", getpid());
        printf("----------------------------------------\n");

        gettimeofday(&start, NULL);

        Matrix AT = transposeMatrix(A);

        gettimeofday(&end, NULL);

        double transposeTime = elapsedTime(start, end);

        printMatrix("Transpose of Matrix A", AT);

        printf("Child PID %d - Transpose Time: %.6f seconds\n", getpid(), transposeTime);

        freeMatrix(AT);
        freeMatrix(A);
        freeMatrix(B);

        exit(0);
    }

    pid_t child3 = fork();

    if(child3 < 0)
    {
        printf("Failed to create average process.\n");
        return 1;
    }

    if(child3 == 0)
    {
        struct timeval start;
        struct timeval end;

        printf("\n----------------------------------------\n");
        printf("Child PID %d - Matrix Average\n", getpid());
        printf("----------------------------------------\n");

        gettimeofday(&start, NULL);

        double average = calculateAverage(A);

        gettimeofday(&end, NULL);

        double averageTime = elapsedTime(start, end);

        printf("Average of Matrix A = %.3f\n", average);
        printf("Child PID %d - Average Time: %.6f seconds\n", getpid(), averageTime);

        freeMatrix(A);
        freeMatrix(B);

        exit(0);
    }

    waitpid(child1, NULL, 0);
    waitpid(child2, NULL, 0);
    waitpid(child3, NULL, 0);

    gettimeofday(&overallEnd, NULL);

    double overallTime = elapsedTime(overallStart, overallEnd);

    printf("\n========================================\n");
    printf("Parent PID %d: All child processes completed.\n", getpid());
    printf("Overall Multi-Process Time: %.6f seconds\n", overallTime);
    printf("========================================\n");

    freeMatrix(A);
    freeMatrix(B);

    return 0;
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
        printf("PID %d - %s Progress: %d%%\n", getpid(), task, progress);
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

    printf("PID %d - Multiplication Progress: 0%%\n", getpid());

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

    printf("PID %d - Transpose Progress: 0%%\n", getpid());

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

    printf("PID %d - Average Progress: 0%%\n", getpid());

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
