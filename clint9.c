#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int main(int argc, char *argv[])
{
    int sockfd, portno;
    struct sockaddr_in serv_addr;

    portno = 1200;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);

    if(sockfd < 0)
    {
        printf("Socket creation failed.\n");
        return 1;
    }

    bzero((char *)&serv_addr, sizeof(serv_addr));

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    serv_addr.sin_port = htons(portno);

    if(connect(
        sockfd,
        (struct sockaddr *)&serv_addr,
        sizeof(serv_addr)
    ) < 0)
    {
        printf("Connection failed.\n");
        close(sockfd);
        return 1;
    }

    /* Scenario */
    int num1;

    printf("Enter an integer: ");
    scanf("%d", &num1);

    write(sockfd, &num1, sizeof(num1));

    int r;

    read(sockfd, &r, sizeof(r));

    if(r == 0)
    {
        printf("Even number\n");
    }
    else
    {
        printf("Odd number\n");
    }

    close(sockfd);

    return 0;
}
