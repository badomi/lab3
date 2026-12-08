#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <arpa/inet.h>

#define PORT 3490
#define QLEN 10
#define BUF_SIZE 4096

void handle_clnt(int sockfd);
void send_err(int sockfd, char *status, char *text);
void send_file(int sockfd, char *path);
void run_cgi(int sockfd, char *path, char *method, char *query, char *body, int body_len);

int main(int argc, char *argv[])
{
    int sockfd, new_fd;
    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;
    socklen_t alen;
    fd_set readfds, activefds;
    int i, maxfd = 0;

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

    fprintf(stderr, "Server up and running. http://127.0.0.1:%d/\n", PORT);
    while (1) {
        readfds = activefds;
        if (select(maxfd + 1, &readfds, NULL, NULL, NULL) < 0) {
            perror("select");
            exit(EXIT_FAILURE);
        }
        for (i = 0; i <= maxfd; i++) {
            if (FD_ISSET(i, &readfds)) {
                if (i == sockfd) {
                    alen = sizeof(client_addr);
                    if ((new_fd = accept(sockfd, (struct sockaddr *)&client_addr, &alen)) < 0) {
                        fprintf(stderr, "accept failed\n");
                        continue;
                    }
                    FD_SET(new_fd, &activefds);
                    if (new_fd > maxfd)
                        maxfd = new_fd;
                }
                else {
                    handle_clnt(i);
                    close(i);
                    FD_CLR(i, &activefds);
                }
            }
        }
    }
    close(sockfd);
}

void handle_clnt(int client_sock)
{
    char msg[BUF_SIZE];
    char method[10], url[256], path[300];
    char *query, *body, *p;
    int len, n, body_len = 0, content_len = 0;

    len = read(client_sock, msg, BUF_SIZE - 1);
    if (len <= 0)
        return;
    msg[len] = '\0';

    body = strstr(msg, "\r\n\r\n");
    if (body != NULL) {
        body += 4;
        p = strstr(msg, "Content-Length:");
        if (p != NULL)
            content_len = atoi(p + 15);
        body_len = len - (body - msg);
        while (body_len < content_len && len < BUF_SIZE - 1) {
            n = read(client_sock, msg + len, BUF_SIZE - 1 - len);
            if (n <= 0)
                break;
            len += n;
            body_len += n;
            msg[len] = '\0';
        }
    }

    sscanf(msg, "%9s %255s", method, url);
    printf("----- request -----\n%s\n-------------------\n", msg);

    query = strchr(url, '?');
    if (query != NULL)
        *query++ = '\0';
    else
        query = "";

    if (strcmp(url, "/") == 0)
        strcpy(url, "/index.html");

    if (strncmp(url, "/cgi-bin/", 9) == 0) {
        sprintf(path, ".%s", url);
        run_cgi(client_sock, path, method, query, body, body_len);
    }
    else if (strcmp(method, "GET") == 0) {
        sprintf(path, "./www%s", url);
        send_file(client_sock, path);
    }
    else if (strcmp(method, "POST") == 0) {
        char head[] = "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\n\r\n";
        write(client_sock, head, strlen(head));
        write(client_sock, "POST로 받은 데이터: ", strlen("POST로 받은 데이터: "));
        if (body != NULL)
            write(client_sock, body, body_len);
        write(client_sock, "\n", 1);
    }
    else
        send_err(client_sock, "400 Bad Request", "Bad Request");
}

void send_err(int client_sock, char *status, char *text)
{
    char buf[512];

    printf("send err %s\n", status);
    sprintf(buf, "HTTP/1.1 %s\r\nServer:MyWebServer\r\nContent-Type:text/html\r\n\r\n"
                 "<html><body><H1>%s</H1></body></html>\r\n", status, text);
    write(client_sock, buf, strlen(buf));
}

void send_file(int client_sock, char *path)
{
    int fd, n;
    char buf[BUF_SIZE], head[256];
    struct stat st;

    if ((fd = open(path, O_RDONLY)) < 0) {
        send_err(client_sock, "404 Not Found", "404 Not Found");
        return;
    }
    fstat(fd, &st);
    printf("send file %s (%ld bytes)\n", path, (long)st.st_size);
    sprintf(head, "HTTP/1.1 200 OK\r\nServer:MyWebServer\r\nContent-Length: %ld\r\n"
                  "Content-Type:text/html; charset=utf-8\r\n\r\n", (long)st.st_size);
    write(client_sock, head, strlen(head));
    while ((n = read(fd, buf, BUF_SIZE)) > 0)
        write(client_sock, buf, n);
    close(fd);
}

void run_cgi(int client_sock, char *path, char *method, char *query, char *body, int body_len)
{
    int p[2];
    pid_t pid;
    char len_str[20];
    char ok[] = "HTTP/1.1 200 OK\r\n";

    if (access(path, X_OK) != 0) {
        send_err(client_sock, "404 Not Found", "CGI program not found");
        return;
    }
    printf("run cgi %s\n", path);
    pipe(p);
    pid = fork();
    if (pid == 0) {
        sprintf(len_str, "%d", body_len);
        setenv("REQUEST_METHOD", method, 1);
        setenv("QUERY_STRING", query, 1);
        setenv("CONTENT_LENGTH", len_str, 1);
        dup2(p[0], 0);
        dup2(client_sock, 1);
        close(p[0]);
        close(p[1]);
        write(1, ok, strlen(ok));
        execl(path, path, NULL);
        perror("execl");
        exit(1);
    }
    close(p[0]);
    if (strcmp(method, "POST") == 0 && body != NULL)
        write(p[1], body, body_len);
    close(p[1]);
    waitpid(pid, NULL, 0);
}
