#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include <unistd.h>
#include <sys/wait.h>

#define MIN_DIM 2
#define MAX_DIM 5
#define MIN_VALUE 1
#define MAX_VALUE 9
#define NUM_WORKERS 4
#define MULT_RESULT 1
#define AVG_RESULT  2

typedef struct
{
    int rows;
    int cols;
    int **data;
} Matrix;

typedef struct
{
    int type;
    int row;
    int col;
    int value;
    double partialSum;
    int elementCount;
    double timeTaken;
    int workerPID;
} Message;

int randomInRange(int min, int max);
Matrix createMatrix(int rows, int cols);
void fillRandom(Matrix matrix);
void printMatrix(char name[], Matrix matrix);
double elapsedTime(struct timeval start, struct timeval end);
void freeMatrix(Matrix matrix);
Matrix transposeMatrix(Matrix source);
Matrix addRandomRow(Matrix matrix);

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
    printf("IPC MATRIX MANIPULATION - TASK 4\n");
    printf("========================================\n\n");
    printf("Main Controller PID: %d\n\n", getpid());

    printMatrix("Matrix A", A);
    printMatrix("Matrix B", B);

    fflush(stdout);

    Matrix C = createMatrix(A.rows, B.cols);

    int multPipe[2];
    int avgPipe[2];

    if(pipe(multPipe) == -1)
    {
        printf("Failed to create multiplication pipe.\n");
        return 1;
    }

    if(pipe(avgPipe) == -1)
    {
        printf("Failed to create average pipe.\n");
        return 1;
    }

    int workerCount = NUM_WORKERS;

    if(workerCount > A.rows)
    {
        workerCount = A.rows;
    }

    if(workerCount < 1)
    {
        workerCount = 1;
    }

    struct timeval overallStart;
    struct timeval overallEnd;

    gettimeofday(&overallStart, NULL);

    pid_t multManager = fork();

    if(multManager < 0)
    {
        printf("Failed to create multiplication manager.\n");
        return 1;
    }

    if(multManager == 0)
    {
        close(multPipe[0]);
        close(avgPipe[0]);
        close(avgPipe[1]);

        printf("Multiplication Manager PID: %d\n", getpid());
        fflush(stdout);

        for(int w = 0; w < workerCount; w++)
        {
            pid_t worker = fork();

            if(worker < 0)
            {
                printf("Failed to create multiplication worker.\n");
                exit(1);
            }

            if(worker == 0)
            {
                for(int i = w; i < A.rows; i += workerCount)
                {
                    for(int j = 0; j < B.cols; j++)
                    {
                        struct timeval start;
                        struct timeval end;

                        gettimeofday(&start, NULL);

                        int sum = 0;

                        for(int k = 0; k < A.cols; k++)
                        {
                            sum += A.data[i][k] * B.data[k][j];
                        }

                        gettimeofday(&end, NULL);

                        Message msg;

                        msg.type = MULT_RESULT;
                        msg.row = i;
                        msg.col = j;
                        msg.value = sum;
                        msg.partialSum = 0;
                        msg.elementCount = 0;
                        msg.timeTaken = elapsedTime(start, end);
                        msg.workerPID = getpid();

                        write(multPipe[1], &msg, sizeof(Message));
                    }
                }

                close(multPipe[1]);

                freeMatrix(A);
                freeMatrix(B);
                freeMatrix(C);

                exit(0);
            }
        }

        for(int i = 0; i < workerCount; i++)
        {
            wait(NULL);
        }

        close(multPipe[1]);

        freeMatrix(A);
        freeMatrix(B);
        freeMatrix(C);

        exit(0);
    }

    pid_t avgManager = fork();

    if(avgManager < 0)
    {
        printf("Failed to create average manager.\n");
        return 1;
    }

    if(avgManager == 0)
    {
        close(avgPipe[0]);
        close(multPipe[0]);
        close(multPipe[1]);

        printf("Average Manager PID: %d\n", getpid());
        fflush(stdout);

        for(int w = 0; w < workerCount; w++)
        {
            pid_t worker = fork();

            if(worker < 0)
            {
                printf("Failed to create average worker.\n");
                exit(1);
            }

            if(worker == 0)
            {
                struct timeval start;
                struct timeval end;

                gettimeofday(&start, NULL);

                double partialSum = 0;
                int elementCount = 0;

                for(int i = w; i < A.rows; i += workerCount)
                {
                    for(int j = 0; j < A.cols; j++)
                    {
                        partialSum += A.data[i][j];
                        elementCount++;
                    }
                }

                gettimeofday(&end, NULL);

                Message msg;

                msg.type = AVG_RESULT;
                msg.row = -1;
                msg.col = -1;
                msg.value = 0;
                msg.partialSum = partialSum;
                msg.elementCount = elementCount;
                msg.timeTaken = elapsedTime(start, end);
                msg.workerPID = getpid();

                write(avgPipe[1], &msg, sizeof(Message));

                close(avgPipe[1]);

                freeMatrix(A);
                freeMatrix(B);
                freeMatrix(C);

                exit(0);
            }
        }

        for(int i = 0; i < workerCount; i++)
        {
            wait(NULL);
        }

        close(avgPipe[1]);

        freeMatrix(A);
        freeMatrix(B);
        freeMatrix(C);

        exit(0);
    }

    close(multPipe[1]);
    close(avgPipe[1]);

    printf("\nStarting IPC result collection...\n\n");

    int totalMultiplicationResults = A.rows * B.cols;

    for(int count = 0; count < totalMultiplicationResults; count++)
    {
        Message msg;

        read(multPipe[0], &msg, sizeof(Message));

        if(msg.type == MULT_RESULT)
        {
            C.data[msg.row][msg.col] = msg.value;

            printf("Controller received from PID %d: C[%d][%d] = %d, time = %.6f sec\n", msg.workerPID, msg.row, msg.col, msg.value, msg.timeTaken);
        }
    }

    close(multPipe[0]);

    double totalSum = 0;
    int totalElements = 0;

    for(int count = 0; count < workerCount; count++)
    {
        Message msg;

        read(avgPipe[0], &msg, sizeof(Message));

        if(msg.type == AVG_RESULT)
        {
            totalSum += msg.partialSum;
            totalElements += msg.elementCount;

            printf("Controller received from Average Worker PID %d: partial sum = %.0f, elements = %d, time = %.6f sec\n", msg.workerPID, msg.partialSum, msg.elementCount, msg.timeTaken);
        }
    }

    close(avgPipe[0]);

    waitpid(multManager, NULL, 0);
    waitpid(avgManager, NULL, 0);

    gettimeofday(&overallEnd, NULL);

    double overallIPCTime = elapsedTime(overallStart, overallEnd);

    double finalAverage = totalSum / totalElements;

    printf("\n========================================\n");
    printf("TASK 4(a) - FINAL IPC RESULTS\n");
    printf("========================================\n");

    printMatrix("Final Multiplication Matrix C = A x B", C);

    printf("Total Sum of Matrix A = %.0f\n", totalSum);
    printf("Total Elements = %d\n", totalElements);
    printf("Final Average of Matrix A = %.3f\n", finalAverage);
    printf("Overall IPC Part A Time = %.6f seconds\n", overallIPCTime);
    printf("========================================\n");

    printf("\n========================================\n");
    printf("TASK 4(b) - TRANSPOSE AND DYNAMIC ROW\n");
    printf("========================================\n\n");

    Matrix CT = transposeMatrix(C);

    printMatrix("Transpose of Multiplication Matrix C", CT);

    CT = addRandomRow(CT);

    printMatrix("Transposed Matrix After Adding Random Row", CT);

    printf("A new random row was dynamically added.\n");
    printf("New Matrix Dimensions = %d x %d\n", CT.rows, CT.cols);
    printf("========================================\n");

    freeMatrix(A);
    freeMatrix(B);
    freeMatrix(C);
    freeMatrix(CT);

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

double elapsedTime(struct timeval start, struct timeval end)
{
    return (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;
}

Matrix transposeMatrix(Matrix source)
{
    Matrix transposed = createMatrix(source.cols, source.rows);

    for(int i = 0; i < source.rows; i++)
    {
        for(int j = 0; j < source.cols; j++)
        {
            transposed.data[j][i] = source.data[i][j];
        }
    }

    return transposed;
}

Matrix addRandomRow(Matrix matrix)
{
    int **temp = realloc(matrix.data, (matrix.rows + 1) * sizeof(int *));

    if(temp == NULL)
    {
        printf("Memory reallocation failed.\n");
        exit(1);
    }

    matrix.data = temp;

    matrix.data[matrix.rows] = malloc(matrix.cols * sizeof(int));

    if(matrix.data[matrix.rows] == NULL)
    {
        printf("Memory allocation failed.\n");
        exit(1);
    }

    for(int j = 0; j < matrix.cols; j++)
    {
        matrix.data[matrix.rows][j] = randomInRange(MIN_VALUE, MAX_VALUE);
    }

    matrix.rows++;

    return matrix;
}

void freeMatrix(Matrix matrix)
{
    for(int i = 0; i < matrix.rows; i++)
    {
        free(matrix.data[i]);
    }

    free(matrix.data);
}
