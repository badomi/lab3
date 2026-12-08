#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main()
{
    char *method = getenv("REQUEST_METHOD");
    char *query = getenv("QUERY_STRING");
    char data[1024] = "";
    int len = 0;
    char *p;

    if (method != NULL && strcmp(method, "POST") == 0) {
        len = atoi(getenv("CONTENT_LENGTH"));
        if (len > 1023)
            len = 1023;
        fread(data, 1, len, stdin);
        data[len] = '\0';
    } else if (query != NULL) {
        strcpy(data, query);
    }

    printf("Content-Type: text/html; charset=utf-8\r\n\r\n");
    printf("<html><body>\n");
    printf("<h2>CGI 실행 결과</h2>\n");
    printf("<p>METHOD: %s</p>\n", method);
    printf("<p>받은 데이터: %s</p>\n", data);
    p = strtok(data, "&");
    while (p != NULL) {
        printf("<p>%s</p>\n", p);
        p = strtok(NULL, "&");
    }
    printf("</body></html>\n");
    return 0;
}
