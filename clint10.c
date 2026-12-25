#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 5000

typedef struct
{
    int rows;
    int cols;
    int *data;
} Matrix;

Matrix createMatrix(int rows, int cols)
{
    Matrix matrix;

    matrix.rows = rows;
    matrix.cols = cols;
    matrix.data = malloc(rows * cols * sizeof(int));

    if(matrix.data == NULL)
    {
        printf("Memory allocation failed.\n");
        exit(1);
    }

    return matrix;
}

void freeMatrix(Matrix matrix)
{
    free(matrix.data);
}

void fillRandomMatrix(Matrix matrix)
{
    for(
        int i = 0;
        i < matrix.rows * matrix.cols;
        i++
    )
    {
        matrix.data[i] = (rand() % 9) + 1;
    }
}

void printMatrix(
    char name[],
    Matrix matrix
)
{
    printf("\n%s (%d x %d):\n", name, matrix.rows, matrix.cols);

    for(int i = 0; i < matrix.rows; i++)
    {
        for(int j = 0; j < matrix.cols; j++)
        {
            printf("%5d", matrix.data[ i * matrix.cols + j ]);
        }

        printf("\n");
    }
}

void sendMatrix(
    int socketNumber,
    Matrix matrix
)
{
    write(socketNumber, &matrix.rows, sizeof(matrix.rows));

    write(socketNumber, &matrix.cols, sizeof(matrix.cols));

    write(socketNumber, matrix.data, matrix.rows * matrix.cols * sizeof(int));
}

Matrix receiveMatrix(
    int socketNumber
)
{
    int rows;
    int cols;

    read(socketNumber, &rows, sizeof(rows));

    read(socketNumber, &cols, sizeof(cols));

    Matrix matrix = createMatrix(rows, cols);

    read(socketNumber, matrix.data, rows * cols * sizeof(int));

    return matrix;
}

int main()
{
    int clientSocket;
    int choice;

    struct sockaddr_in serverAddress;

    srand(time(NULL) ^ getpid());

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if(clientSocket < 0)
    {
        printf("Socket creation failed.\n");
        return 1;
    }

    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;

    serverAddress.sin_port = htons(PORT);

    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if(connect(
        clientSocket,
        (struct sockaddr *)&serverAddress,
        sizeof(serverAddress)
    ) < 0)
    {
        printf("Connection failed.\n");

        close(clientSocket);
        return 1;
    }

   
printf("========================================\n");
    printf("DISTRIBUTED MATRIX CLIENT\n");
    printf("========================================\n");

    printf("1. Matrix Multiplication\n");
    printf("2. Matrix Transposition\n");
    printf("3. Matrix Average\n");
    printf("4. Download Server Log\n");
    printf("Choice: ");

    scanf("%d", &choice);

    write(clientSocket, &choice, sizeof(choice));

    if(choice == 1)
    {
        int rowsA;
        int colsA;
        int colsB;

        printf("Enter Matrix A rows and columns: ");

        scanf("%d %d", &rowsA, &colsA);

        printf("Enter Matrix B columns: ");

        scanf("%d", &colsB);

        Matrix A = createMatrix(rowsA, colsA);

        Matrix B = createMatrix(colsA, colsB);

        fillRandomMatrix(A);
        fillRandomMatrix(B);

        printMatrix("Generated Matrix A", A);

        printMatrix("Generated Matrix B", B);

        sendMatrix(clientSocket, A);

        sendMatrix(clientSocket, B);

        int status;

        read(clientSocket, &status, sizeof(status));

        if(status == 0)
        {
            printf("Matrices cannot be multiplied.\n");
        }
        else
        {
            Matrix C = receiveMatrix(clientSocket);

            printMatrix("Multiplication Result", C);

            freeMatrix(C);
        }

        freeMatrix(A);
        freeMatrix(B);
    }
    else if(choice == 2)
    {
        int rows;
        int cols;

        printf("Enter Matrix rows and columns: ");

        scanf("%d %d", &rows, &cols);

        Matrix A = createMatrix(rows, cols);

        fillRandomMatrix(A);

        printMatrix("Generated Matrix A", A);

        sendMatrix(clientSocket, A);

        Matrix T = receiveMatrix(clientSocket);

        printMatrix("Transpose Result", T);

        freeMatrix(A);
        freeMatrix(T);
    }
    else if(choice == 3)
    {
        int rows;
        int cols;

        printf("Enter Matrix rows and columns: ");

        scanf("%d %d", &rows, &cols);

        Matrix A = createMatrix(rows, cols);

        fillRandomMatrix(A);

        printMatrix("Generated Matrix A", A);

        sendMatrix(clientSocket, A);

        double average;

        read(clientSocket, &average, sizeof(average));

        printf("\nAverage = %.3f\n", average);

        freeMatrix(A);
    }
    else if(choice == 4)
    {
        int exists;

        read(clientSocket, &exists, sizeof(exists));

        if(exists == 0)
        {
            printf("Server log does not exist.\n");
        }
        else
        {
            printf("\n========================================\n");
            printf("SERVER LOG\n");
            printf("========================================\n");

            while(1)
            {
                int len;

                read(clientSocket, &len, sizeof(len));

                if(len == 0)
                {
                    break;
                }

                char buffer[512];

                read(clientSocket, buffer, len);

                buffer[len] = '\0';

                printf("%s", buffer);
            }
        }
    }
    else
    {
        printf("Invalid choice.\n");
    }

    close(clientSocket);

    return 0;
}

