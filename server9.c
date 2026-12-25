#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main(int argc, char *argv[])
{
    int sockfd, newsockfd, portno, clilen, n;
    struct sockaddr_in serv_addr, cli_addr;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);

    if(sockfd < 0)
    {
        printf("Socket creation failed.\n");
        return 1;
    }

    portno = 1200;

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(portno);
    serv_addr.sin_addr.s_addr = INADDR_ANY;

    if(bind( sockfd,(struct sockaddr *)&serv_addr,sizeof(serv_addr)) < 0){
        printf("Bind failed.\n");
        close(sockfd);
        return 1;
    }

    listen(sockfd, 5);

    while(1)
    {
        clilen = sizeof(cli_addr);

        printf("Server 9 is ON...\n");

        // Accept client connection
        newsockfd = accept(sockfd,(struct sockaddr *)&cli_addr,(socklen_t *)&clilen);

        if(newsockfd < 0)
        {
            printf("Accept failed.\n");
            continue;
        }

        // Scenario
        int r;
        int num;

        read(newsockfd, &num, sizeof(num));

        if(num % 2 == 0)
        {
            r = 0;
            write(newsockfd, &r, sizeof(r));
        }
        else
        {
            r = 1;
            write(newsockfd, &r, sizeof(r));
        }

        close(newsockfd);
    }

    close(sockfd);

    return 0;
}