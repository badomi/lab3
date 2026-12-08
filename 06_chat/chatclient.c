#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 3490
#define MAXDATASIZE 256

int main(int argc, char *argv[])
{
    int sockfd, numbytes;
    char buf[MAXDATASIZE], msg[MAXDATASIZE + 32];
    struct sockaddr_in serv_addr;
    fd_set readfds;

    if (argc != 3) {
        fprintf(stderr, "usage: chatclient <SERVER IP> <NAME>\n");
        exit(1);
    }
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket");
        exit(1);
    }
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = inet_addr(argv[1]);
    serv_addr.sin_port = htons(PORT);
    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1) {
        perror("connect");
        exit(1);
    }
    printf("[%s] 채팅방 입장 (quit 입력시 종료)\n", argv[2]);
    sprintf(msg, "*** %s 님이 들어왔습니다 ***\n", argv[2]);
    send(sockfd, msg, strlen(msg), 0);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(0, &readfds);
        FD_SET(sockfd, &readfds);
        if (select(sockfd + 1, &readfds, NULL, NULL, NULL) < 0) {
            perror("select");
            exit(1);
        }
        if (FD_ISSET(0, &readfds)) {
            if (fgets(buf, MAXDATASIZE, stdin) == NULL)
                break;
            if (strcmp(buf, "quit\n") == 0)
                break;
            sprintf(msg, "[%s] %s", argv[2], buf);
            send(sockfd, msg, strlen(msg), 0);
        }
        if (FD_ISSET(sockfd, &readfds)) {
            numbytes = recv(sockfd, buf, MAXDATASIZE - 1, 0);
            if (numbytes <= 0) {
                printf("서버 연결이 끊어졌습니다\n");
                break;
            }
            buf[numbytes] = '\0';
            printf("%s", buf);
        }
    }
    sprintf(msg, "*** %s 님이 나갔습니다 ***\n", argv[2]);
    send(sockfd, msg, strlen(msg), 0);
    close(sockfd);
    return 0;
}
