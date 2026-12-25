#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>

#define SERVER_PORT 5000
#define TIME_PORT 6000
#define WORKERS 4
#define MAX_CLIENTS 10
#define LOG_FILE "server_log.txt"

pthread_mutex_t logLock;
pthread_mutex_t timeLock;

int timeRequestPipe[2];
int timeResponsePipe[2];

typedef struct
{
    int rows;
    int cols;
    int *data;
} Matrix;

typedef struct
{
    int clientSocket;
    int clientNumber;
} ClientData;

typedef struct
{
    Matrix A;
    Matrix T;
    int startRow;
    int endRow;
} TransposeWorkerData;

typedef struct
{
    int row;
    int col;
    int value;
} CellMessage;

typedef struct
{
    long partialSum;
    int count;
} AverageMessage;


void runGlobalTimeServer()
{
    int serverSocket;
    int clientSocket;

    struct sockaddr_in serverAddress;
    struct sockaddr_in clientAddress;

    socklen_t clientLength;

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if(serverSocket < 0)
    {
        exit(1);
    }

    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(TIME_PORT);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if(bind(
        serverSocket,
        (struct sockaddr *)&serverAddress,
        sizeof(serverAddress)
    ) < 0)
    {
        close(serverSocket);
        exit(1);
    }

    listen(serverSocket, 5);

    while(1)
    {
        clientLength = sizeof(clientAddress);

        clientSocket = accept(serverSocket, (struct sockaddr *)&clientAddress, &clientLength);

        if(clientSocket < 0)
        {
            continue;
        }

        time_t now;
        struct tm *timeInfo;
        char timeText[64];

        now = time(NULL);
        timeInfo = localtime(&now);

        strftime(timeText, sizeof(timeText), "%Y-%m-%d %H:%M:%S", timeInfo);

        write(clientSocket, timeText, sizeof(timeText));

        close(clientSocket);
    }
}


void runTimeProcess()
{
    int request;

    close(timeRequestPipe[1]);
    close(timeResponsePipe[0]);

    while(read(
        timeRequestPipe[0],
        &request,
        sizeof(request)
    ) > 0)
    {
        if(request == 0)
        {
            break;
        }

        int timeSocket;
        struct sockaddr_in timeServerAddress;

        char timeText[64] = "TIME_UNAVAILABLE";

        timeSocket = socket(AF_INET, SOCK_STREAM, 0);

        if(timeSocket >= 0)
        {
            memset(&timeServerAddress, 0, sizeof(timeServerAddress));

            timeServerAddress.sin_family = AF_INET;
            timeServerAddress.sin_port = htons(TIME_PORT);
            timeServerAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

            if(connect(
                timeSocket,
                (struct sockaddr *)&timeServerAddress,
                sizeof(timeServerAddress)
            ) == 0)
            {
                read(timeSocket, timeText, sizeof(timeText));
            }

            close(timeSocket);
        }

        write(timeResponsePipe[1], timeText, sizeof(timeText));
    }

    close(timeRequestPipe[0]);
    close(timeResponsePipe[1]);

    exit(0);
}

void getGlobalTime(char timeText[])
{
    int request = 1;

    pthread_mutex_lock(&timeLock);

    write(timeRequestPipe[1], &request, sizeof(request));

    read(timeResponsePipe[0], timeText, 64);

    pthread_mutex_unlock(&timeLock);
}


void logTransaction(char message[])
{
    FILE *file;
    char timeText[64];

    getGlobalTime(timeText);

    pthread_mutex_lock(&logLock);

    file = fopen(LOG_FILE, "a");

    if(file != NULL)
    {
        fprintf(file, "[%s] %s\n", timeText, message);

        fclose(file);
    }

    pthread_mutex_unlock(&logLock);
}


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

void sendMatrix(int socketNumber, Matrix matrix)
{
    write(socketNumber, &matrix.rows, sizeof(matrix.rows));

    write(socketNumber, &matrix.cols, sizeof(matrix.cols));

    write(socketNumber, matrix.data, matrix.rows * matrix.cols * sizeof(int));
}

Matrix receiveMatrix(int socketNumber)
{
    int rows;
    int cols;

    read(socketNumber, &rows, sizeof(rows));
    read(socketNumber, &cols, sizeof(cols));

    Matrix matrix = createMatrix(rows, cols);

    read(socketNumber, matrix.data, rows * cols * sizeof(int));

    return matrix;
}

double elapsedTime(
    struct timeval start,
    struct timeval end
)
{
    return
        (end.tv_sec - start.tv_sec) +
        (end.tv_usec - start.tv_usec) / 1000000.0;
}



void multiplyProcess(Matrix A, Matrix B, Matrix C)
{
    int fd[2];

    if(pipe(fd) == -1)
    {
        printf("Pipe creation failed.\n");
        return;
    }

    pid_t pids[WORKERS];

    int rowsPerWorker = A.rows / WORKERS;
    int currentRow = 0;

    for(int w = 0; w < WORKERS; w++)
    {
        int startRow = currentRow;
        int endRow;

        if(w == WORKERS - 1)
        {
            endRow = A.rows;
        }
        else
        {
            endRow = currentRow + rowsPerWorker;
        }

        currentRow = endRow;

        pids[w] = fork();

        if(pids[w] == 0)
        {
            close(fd[0]);

            for(int i = startRow; i < endRow; i++)
            {
                for(int j = 0; j < B.cols; j++)
                {
                    int sum = 0;

                    for(int k = 0; k < A.cols; k++)
                    {
                        sum += A.data[i * A.cols + k] * B.data[k * B.cols + j];
                    }

                    CellMessage message;

                    message.row = i;
                    message.col = j;
                    message.value = sum;

                    write(fd[1], &message, sizeof(message));
                }
            }

            close(fd[1]);
            exit(0);
        }
    }

    close(fd[1]);

    int totalCells = A.rows * B.cols;

    for(int i = 0; i < totalCells; i++)
    {
        CellMessage message;

        read(fd[0], &message, sizeof(message));

        C.data[
            message.row * C.cols +
            message.col
        ] = message.value;
    }

    close(fd[0]);

    for(int w = 0; w < WORKERS; w++)
    {
        waitpid(pids[w], NULL, 0);
    }
}



void *transposeWorker(void *arg)
{
    TransposeWorkerData *data = (TransposeWorkerData *)arg;

    for(
        int i = (*data).startRow;
        i < (*data).endRow;
        i++
    )
    {
        for(int j = 0; j < (*data).A.cols; j++)
        {
            (*data).T.data[ j * (*data).T.cols + i ] = (*data).A.data[ i * (*data).A.cols + j ];
        }
    }

    return NULL;
}

void transposeThreaded(Matrix A, Matrix T)
{
    pthread_t workers[WORKERS];
    TransposeWorkerData workerData[WORKERS];

    int rowsPerWorker = A.rows / WORKERS;
    int currentRow = 0;

    for(int i = 0; i < WORKERS; i++)
    {
        workerData[i].A = A;
        workerData[i].T = T;
        workerData[i].startRow = currentRow;

        if(i == WORKERS - 1)
        {
            workerData[i].endRow = A.rows;
        }
        else
        {
            workerData[i].endRow = currentRow + rowsPerWorker;
        }

        currentRow = workerData[i].endRow;

        pthread_create(&workers[i], NULL, transposeWorker, &workerData[i]);
    }

    for(int i = 0; i < WORKERS; i++)
    {
        pthread_join(workers[i], NULL);
    }
}


double averageProcess(Matrix A)
{
    int fd[2];

    if(pipe(fd) == -1)
    {
        printf("Pipe creation failed.\n");
        return 0;
    }

    pid_t pids[WORKERS];

    int rowsPerWorker = A.rows / WORKERS;
    int currentRow = 0;

    for(int w = 0; w < WORKERS; w++)
    {
        int startRow = currentRow;
        int endRow;

        if(w == WORKERS - 1)
        {
            endRow = A.rows;
        }
        else
        {
            endRow = currentRow + rowsPerWorker;
        }

        currentRow = endRow;

        pids[w] = fork();

        if(pids[w] == 0)
        {
            close(fd[0]);

            AverageMessage message;

            message.partialSum = 0;
            message.count = 0;

            for(int i = startRow; i < endRow; i++)
            {
                for(int j = 0; j < A.cols; j++)
                {
                    message.partialSum += A.data[i * A.cols + j];

                    message.count++;
                }
            }

            write(fd[1], &message, sizeof(message));

            close(fd[1]);
            exit(0);
        }
    }

    close(fd[1]);

    long totalSum = 0;
    int totalCount = 0;

    for(int w = 0; w < WORKERS; w++)
    {
        AverageMessage message;

        read(fd[0], &message, sizeof(message));

        totalSum += message.partialSum;
        totalCount += message.count;
    }

    close(fd[0]);

    for(int w = 0; w < WORKERS; w++)
    {
        waitpid(pids[w], NULL, 0);
    }

    return (double)totalSum / totalCount;
}



void *handleClient(void *arg)
{
    ClientData *clientData = (ClientData *)arg;

    int clientSocket = (*clientData).clientSocket;

    int clientNumber = (*clientData).clientNumber;

    char logMessage[256];

    sprintf(logMessage, "Client %d handler thread started", clientNumber);
    logTransaction(logMessage);

    int choice;

    if(read(
        clientSocket,
        &choice,
        sizeof(choice)
    ) <= 0)
    {
        sprintf(logMessage, "ERROR: Client %d request could not be read", clientNumber);
        logTransaction(logMessage);

        close(clientSocket);
        return NULL;
    }

    sprintf(logMessage, "Client %d request received: operation %d", clientNumber, choice);
    logTransaction(logMessage);

    struct timeval start;
    struct timeval end;

    gettimeofday(&start, NULL);

    if(choice == 1)
    {
        Matrix A = receiveMatrix(clientSocket);

        Matrix B = receiveMatrix(clientSocket);

        if(A.cols != B.rows)
        {
            int status = 0;

            write(clientSocket, &status, sizeof(status));

            sprintf(logMessage, "ERROR: Client %d multiplication matrices are incompatible", clientNumber);
            logTransaction(logMessage);

            freeMatrix(A);
            freeMatrix(B);

            close(clientSocket);

            sprintf(logMessage, "Client %d disconnected", clientNumber);
            logTransaction(logMessage);

            return NULL;
        }

        int status = 1;

        write(clientSocket, &status, sizeof(status));

        Matrix C = createMatrix(A.rows, B.cols);

        sprintf(logMessage, "Client %d multiplication assigned to process workers", clientNumber);
        logTransaction(logMessage);

        logTransaction("Multiplication worker processes created");

        multiplyProcess(A, B, C);

        logTransaction("Multiplication worker processes terminated");

        sendMatrix(clientSocket, C);

        sprintf(logMessage, "Client %d multiplication result completed: %d x %d matrix", clientNumber, C.rows, C.cols);
        logTransaction(logMessage);

        freeMatrix(A);
        freeMatrix(B);
        freeMatrix(C);
    }
    else if(choice == 2)
    {
        Matrix A = receiveMatrix(clientSocket);

        Matrix T = createMatrix(A.cols, A.rows);

        sprintf(logMessage, "Client %d transpose assigned to thread workers", clientNumber);
        logTransaction(logMessage);

        logTransaction("Transpose worker threads created");

        transposeThreaded(A, T);

        logTransaction("Transpose worker threads terminated");

        sendMatrix(clientSocket, T);

        sprintf(logMessage, "Client %d transpose result completed: %d x %d matrix", clientNumber, T.rows, T.cols);
        logTransaction(logMessage);

        freeMatrix(A);
        freeMatrix(T);
    }
    else if(choice == 3)
    {
        Matrix A = receiveMatrix(clientSocket);

        sprintf(logMessage, "Client %d average assigned to process workers", clientNumber);
        logTransaction(logMessage);

        logTransaction("Average worker processes created");

        double average = averageProcess(A);

        logTransaction("Average worker processes terminated");

        write(clientSocket, &average, sizeof(average));

        sprintf(logMessage, "Client %d average result = %.3f", clientNumber, average);
        logTransaction(logMessage);

        freeMatrix(A);
    }
    else if(choice == 4)
    {
        logTransaction("Server log download request received");

        pthread_mutex_lock(&logLock);

        FILE *file = fopen(LOG_FILE, "r");

        if(file == NULL)
        {
            int exists = 0;

            write(clientSocket, &exists, sizeof(exists));
        }
        else
        {
            int exists = 1;

            write(clientSocket, &exists, sizeof(exists));

            char buffer[512];

            while(
                fgets(
                    buffer,
                    sizeof(buffer),
                    file
                ) != NULL
            )
            {
                int len = strlen(buffer);

                write(clientSocket, &len, sizeof(len));

                write(clientSocket, buffer, len);
            }

            int len = 0;

            write(clientSocket, &len, sizeof(len));

            fclose(file);
        }

        pthread_mutex_unlock(&logLock);
    }
    else
    {
        sprintf(logMessage, "ERROR: Client %d sent invalid operation", clientNumber);

        logTransaction(logMessage);
    }

    gettimeofday(&end, NULL);

    double operationTime = elapsedTime(start, end);

    sprintf(logMessage, "Client %d request execution time = %.6f seconds", clientNumber, operationTime);

    logTransaction(logMessage);

    close(clientSocket);

    sprintf(logMessage, "Client %d disconnected", clientNumber);
    logTransaction(logMessage);

    sprintf(logMessage, "Client %d handler thread terminated", clientNumber);
    logTransaction(logMessage);

    return NULL;
}



int main()
{
    int serverSocket;
    int clientSocket;

    struct sockaddr_in serverAddress;
    struct sockaddr_in clientAddress;

    socklen_t clientLength;

    pthread_t clientThreads[MAX_CLIENTS];
    ClientData clientData[MAX_CLIENTS];

    int clientCount = 0;

    pid_t globalTimeProcess = fork();

    if(globalTimeProcess < 0)
    {
        printf("Global time server process creation failed.\n");
        return 1;
    }

    if(globalTimeProcess == 0)
    {
        runGlobalTimeServer();
        exit(0);
    }

    sleep(1);

    if(pipe(timeRequestPipe) == -1)
    {
        printf("Time request pipe failed.\n");
        return 1;
    }

    if(pipe(timeResponsePipe) == -1)
    {
        printf("Time response pipe failed.\n");
        return 1;
    }

    pid_t timeProcess = fork();

    if(timeProcess < 0)
    {
        printf("Time process creation failed.\n");
        return 1;
    }

    if(timeProcess == 0)
    {
        runTimeProcess();
    }

    close(timeRequestPipe[0]);
    close(timeResponsePipe[1]);

    pthread_mutex_init(&logLock, NULL);

    pthread_mutex_init(&timeLock, NULL);

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if(serverSocket < 0)
    {
        printf("Socket creation failed.\n");
        return 1;
    }

    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;

    serverAddress.sin_port = htons(SERVER_PORT);

    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if(bind(
        serverSocket,
        (struct sockaddr *)&serverAddress,
        sizeof(serverAddress)
    ) < 0)
    {
        printf("Bind failed.\n");
        close(serverSocket);
        return 1;
    }

    if(listen(
        serverSocket,
        5
    ) < 0)
    {
        printf("Listen failed.\n");
        close(serverSocket);
        return 1;
    }

    printf("Matrix Server is running on port %d...\n", SERVER_PORT);

    printf("Global Time Server Process PID: %d\n", globalTimeProcess);

    printf("Time Process PID: %d\n", timeProcess);

    logTransaction("SYSTEM STATUS: Matrix Server started");

    logTransaction("SYSTEM STATUS: Server is listening for clients");

    while(clientCount < MAX_CLIENTS)
    {
        clientLength = sizeof(clientAddress);

        clientSocket = accept(serverSocket, (struct sockaddr *)&clientAddress, &clientLength);

        if(clientSocket < 0)
        {
            logTransaction("ERROR: accept failed");

            continue;
        }

        clientData[clientCount].clientSocket = clientSocket;

        clientData[clientCount].clientNumber = clientCount + 1;

        char logMessage[128];

        sprintf(logMessage, "Client %d connected", clientCount + 1);

        logTransaction(logMessage);

        if(pthread_create(
            &clientThreads[clientCount],
            NULL,
            handleClient,
            &clientData[clientCount]
        ) != 0)
        {
            logTransaction("ERROR: client handler thread creation failed");

            close(clientSocket);
            continue;
        }

        sprintf(logMessage, "Client %d handler thread created", clientCount + 1);

        logTransaction(logMessage);

        clientCount++;
    }

    for(int i = 0; i < clientCount; i++)
    {
        pthread_join(clientThreads[i], NULL);
    }

    logTransaction("SYSTEM STATUS: Matrix Server stopping");

    int stopRequest = 0;

    pthread_mutex_lock(&timeLock);

    write(timeRequestPipe[1], &stopRequest, sizeof(stopRequest));

    pthread_mutex_unlock(&timeLock);

    close(timeRequestPipe[1]);
    close(timeResponsePipe[0]);

    waitpid(timeProcess, NULL, 0);

    kill(globalTimeProcess, SIGTERM);

    waitpid(globalTimeProcess, NULL, 0);

    pthread_mutex_destroy(&logLock);

    pthread_mutex_destroy(&timeLock);

    close(serverSocket);

    return 0;
}
