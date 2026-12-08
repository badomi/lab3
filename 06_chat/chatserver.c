#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT 3490
#define QLEN 6

int main(int argc, char *argv[])
{
    struct sockaddr_in server_addr;
    int sockfd, new_fd;
    struct sockaddr_in cad;
    socklen_t alen;
    fd_set readfds, activefds;
    int i, j, maxfd = 0, numbytes;
    char buf[256];

    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket() failed");
        exit(1);
    }
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind() failed");
        exit(1);
    }
    if (listen(sockfd, QLEN) < 0) {
        fprintf(stderr, "listen failed\n");
        exit(1);
    }

    FD_ZERO(&activefds);
    FD_SET(sockfd, &activefds);
    maxfd = sockfd;

    fprintf(stderr, "Chat server up and running.\n");
    while (1) {
        readfds = activefds;
        if (select(maxfd + 1, &readfds, NULL, NULL, NULL) < 0) {
            perror("select");
            exit(EXIT_FAILURE);
        }
        for (i = 0; i <= maxfd; ++i) {
            if (!FD_ISSET(i, &readfds))
                continue;
            if (i == sockfd) {
                alen = sizeof(cad);
                if ((new_fd = accept(sockfd, (struct sockaddr *)&cad, &alen)) < 0) {
                    fprintf(stderr, "accept failed\n");
                    continue;
                }
                FD_SET(new_fd, &activefds);
                if (new_fd > maxfd)
                    maxfd = new_fd;
                printf("SERVER: 접속 %s (fd=%d)\n", inet_ntoa(cad.sin_addr), new_fd);
            }
            else {
                numbytes = recv(i, buf, sizeof(buf) - 1, 0);
                if (numbytes <= 0) {
                    printf("SERVER: 접속 종료 (fd=%d)\n", i);
                    close(i);
                    FD_CLR(i, &activefds);
                    continue;
                }
                buf[numbytes] = '\0';
                printf("SERVER: fd=%d -> %s", i, buf);
                for (j = 0; j <= maxfd; j++) {
                    if (FD_ISSET(j, &activefds) && j != sockfd && j != i)
                        send(j, buf, numbytes, 0);
                }
            }
        }
    }
    close(sockfd);
}
