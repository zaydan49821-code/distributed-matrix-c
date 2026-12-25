#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>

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
    printf("SEQUENTIAL MATRIX MANIPULATION\n");
    printf("========================================\n\n");

    printMatrix("Matrix A", A);
    printMatrix("Matrix B", B);

    struct timeval start;
    struct timeval end;
    struct timeval overallStart;
    struct timeval overallEnd;

    double multiplicationTime;
    double transposeTime;
    double averageTime;
    double overallTime;

    gettimeofday(&overallStart, NULL);

    gettimeofday(&start, NULL);
    Matrix C = multiplyMatrices(A, B);
    gettimeofday(&end, NULL);
    multiplicationTime = elapsedTime(start, end);

    gettimeofday(&start, NULL);
    Matrix AT = transposeMatrix(A);
    gettimeofday(&end, NULL);
    transposeTime = elapsedTime(start, end);

    gettimeofday(&start, NULL);
    double average = calculateAverage(A);
    gettimeofday(&end, NULL);
    averageTime = elapsedTime(start, end);

    gettimeofday(&overallEnd, NULL);
    overallTime = elapsedTime(overallStart, overallEnd);

    printf("\n========================================\n");
    printf("Sequential Execution Order\n");
    printf("========================================\n");

    printf("1. Matrix Multiplication\n");
    printf("2. Matrix Transposition\n");
    printf("3. Matrix Average Calculation\n\n");

    printMatrix("Result C = A x B", C);
    printMatrix("Transpose of Matrix A", AT);

    printf("Average of Matrix A = %.3f\n\n", average);

    printf("========================================\n");
    printf("Execution Times\n");
    printf("========================================\n");

    printf("Matrix Multiplication : %.6f seconds\n", multiplicationTime);
    printf("Matrix Transposition  : %.6f seconds\n", transposeTime);
    printf("Matrix Average        : %.6f seconds\n", averageTime);
    printf("Overall Sequential    : %.6f seconds\n", overallTime);
    printf("========================================\n");

    freeMatrix(A);
    freeMatrix(B);
    freeMatrix(C);
    freeMatrix(AT);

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

Matrix multiplyMatrices(Matrix A, Matrix B)
{
    if(A.cols != B.rows)
    {
        printf("Matrices cannot be multiplied.\n");
        exit(1);
    }

    Matrix C = createMatrix(A.rows, B.cols);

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
    }

    return C;
}

Matrix transposeMatrix(Matrix A)
{
    Matrix AT = createMatrix(A.cols, A.rows);

    for(int i = 0; i < A.rows; i++)
    {
        for(int j = 0; j < A.cols; j++)
        {
            AT.data[j][i] = A.data[i][j];
        }
    }

    return AT;
}

double calculateAverage(Matrix A)
{
    double sum = 0;

    for(int i = 0; i < A.rows; i++)
    {
        for(int j = 0; j < A.cols; j++)
        {
            sum = sum + A.data[i][j];
        }
    }

    return sum / (A.rows * A.cols);
}

double elapsedTime(struct timeval start, struct timeval end)
{
    double time;

    time = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;

    return time;
}

void freeMatrix(Matrix matrix)
{
    for(int i = 0; i < matrix.rows; i++)
    {
        free(matrix.data[i]);
    }

    free(matrix.data);
}
