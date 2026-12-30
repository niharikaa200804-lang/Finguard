
#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define PORT 8080
#define REQUEST_SIZE 32768

static int send_all(SOCKET s, const char *data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        int n = send(s, data + sent, (int)(len - sent), 0);
        if (n <= 0) return 0;
        sent += (size_t)n;
    }
    return 1;
}

static void respond(SOCKET s, const char *status,
                    const char *type, const char *body) {
    char header[512];
    size_t len = strlen(body);
    int n = snprintf(header, sizeof(header),
        "HTTP/1.1 %s\r\nContent-Type: %s\r\n"
        "Content-Length: %zu\r\nConnection: close\r\n"
        "Cache-Control: no-store\r\n\r\n",
        status, type, len);
    send_all(s, header, (size_t)n);
    send_all(s, body, len);
}

static void decode(char *s) {
    char *src = s, *dst = s;
    while (*src) {
        if (*src == '+') {
            *dst++ = ' ';
            src++;
        } else if (*src == '%' &&
                   isxdigit((unsigned char)src[1]) &&
                   isxdigit((unsigned char)src[2])) {
            char hex[3] = {src[1], src[2], '\0'};
            *dst++ = (char)strtol(hex, NULL, 16);
            src += 3;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

static void field(const char *body, const char *key,
                  char *out, size_t cap) {
    out[0] = '\0';
    char search[80];
    snprintf(search, sizeof(search), "%s=", key);
    const char *p = strstr(body, search);
    if (!p || (p != body && p[-1] != '&')) return;
    p += strlen(search);
    size_t i = 0;
    while (*p && *p != '&' && i + 1 < cap)
        out[i++] = *p++;
    out[i] = '\0';
    decode(out);
}

static void clean_field(char *s) {
    for (; *s; s++)
        if (*s == '|' || *s == '\r' || *s == '\n')
            *s = ' ';
}

static void handle_client(SOCKET client) {
    char request[REQUEST_SIZE];
    size_t used = 0;
    request[0] = '\0';

    /* Read the HTTP headers first. */
    while (used < sizeof(request) - 1) {
        int n = recv(client, request + used,
                     (int)(sizeof(request) - 1 - used), 0);
        if (n <= 0) return;
        used += (size_t)n;
        request[used] = '\0';
        if (strstr(request, "\r\n\r\n")) break;
    }

    char *end_headers = strstr(request, "\r\n\r\n");
    if (!end_headers) {
        respond(client, "400 Bad Request", "text/plain", "Bad request");
        return;
    }

    size_t header_size = (size_t)(end_headers + 4 - request);
    size_t content_length = 0;
    char *cl = strstr(request, "Content-Length:");
    if (cl && cl < end_headers)
        content_length = (size_t)strtoul(cl + 15, NULL, 10);

    if (content_length > sizeof(request) - header_size - 1) {
        respond(client, "413 Content Too Large", "text/plain",
                "Request too large");
        return;
    }

    /* Read the remainder of the POST body, if any. */
    while (used < header_size + content_length) {
        int n = recv(client, request + used,
                     (int)(header_size + content_length - used), 0);
        if (n <= 0) return;
        used += (size_t)n;
        request[used] = '\0';
    }

    char method[8] = "", path[256] = "";
    sscanf(request, "%7s %255s", method, path);
    char *query = strchr(path, '?');
    if (query) *query = '\0';

    char *body = request + header_size;
    body[content_length] = '\0';

    if (strcmp(method, "GET") == 0 &&
        (strcmp(path, "/") == 0 ||
         strcmp(path, "/index.html") == 0)) {
        FILE *f = fopen("web/index.html", "rb");
        if (!f) {
            respond(client, "500 Internal Server Error",
                    "text/plain", "Cannot open web/index.html");
            return;
        }
        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        rewind(f);
        if (size < 0 || size > 2000000) {
            fclose(f);
            respond(client, "500 Internal Server Error",
                    "text/plain", "Invalid HTML file size");
            return;
        }
        char *html = malloc((size_t)size + 1);
        if (!html) {
            fclose(f);
            respond(client, "500 Internal Server Error",
                    "text/plain", "Out of memory");
            return;
        }
        size_t count = fread(html, 1, (size_t)size, f);
        fclose(f);
        html[count] = '\0';
        respond(client, "200 OK", "text/html; charset=utf-8", html);
        free(html);
        return;
    }

    if (strcmp(method, "GET") == 0 &&
        strcmp(path, "/api/expenses") == 0) {
        FILE *f = fopen("expenses.txt", "rb");
        if (!f) {
            respond(client, "200 OK", "text/plain; charset=utf-8", "");
            return;
        }
        char data[200000];
        size_t count = fread(data, 1, sizeof(data) - 1, f);
        fclose(f);
        data[count] = '\0';
        respond(client, "200 OK", "text/plain; charset=utf-8", data);
        return;
    }

    if (strcmp(method, "POST") == 0 &&
        strcmp(path, "/api/expenses") == 0) {
        char amount[40], category[100], date[40], note[300];
        field(body, "amount", amount, sizeof(amount));
        field(body, "category", category, sizeof(category));
        field(body, "date", date, sizeof(date));
        field(body, "note", note, sizeof(note));
        clean_field(category);
        clean_field(date);
        clean_field(note);

        char *end;
        double value = strtod(amount, &end);
        if (amount[0] == '\0' || *end != '\0' ||
            value <= 0 || category[0] == '\0' || date[0] == '\0') {
            respond(client, "400 Bad Request", "text/plain",
                    "Please provide a valid amount, category and date.");
            return;
        }

        FILE *f = fopen("expenses.txt", "a");
        if (!f) {
            respond(client, "500 Internal Server Error",
                    "text/plain", "Cannot open expenses.txt for writing");
            return;
        }
        fprintf(f, "%.2f|%s|%s|%s\n", value, category, date, note);
        fclose(f);
        respond(client, "200 OK", "text/plain", "Expense saved");
        return;
    }

    if (strcmp(method, "GET") == 0 &&
        strcmp(path, "/api/budget") == 0) {
        char value[80] = "0";
        FILE *f = fopen("budget.txt", "r");
        if (f) {
            if (!fgets(value, sizeof(value), f))
                strcpy(value, "0");
            fclose(f);
            value[strcspn(value, "\r\n")] = '\0';
        }
        respond(client, "200 OK", "text/plain", value);
        return;
    }

    if (strcmp(method, "POST") == 0 &&
        strcmp(path, "/api/budget") == 0) {
        char amount[80];
        field(body, "amount", amount, sizeof(amount));
        char *end;
        double value = strtod(amount, &end);
        if (amount[0] == '\0' || *end != '\0' || value < 0) {
            respond(client, "400 Bad Request", "text/plain",
                    "Enter a valid non-negative budget.");
            return;
        }
        FILE *f = fopen("budget.txt", "w");
        if (!f) {
            respond(client, "500 Internal Server Error",
                    "text/plain", "Cannot save budget.txt");
            return;
        }
        fprintf(f, "%.2f\n", value);
        fclose(f);
        respond(client, "200 OK", "text/plain", "Budget saved");
        return;
    }

    respond(client, "404 Not Found", "text/plain", "Page not found");
}

int main(void) {
    WSADATA wsa;
    SOCKET server_socket;
    struct sockaddr_in address;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        puts("Winsock initialization failed.");
        return 1;
    }

    server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_socket == INVALID_SOCKET) {
        puts("Could not create socket.");
        WSACleanup();
        return 1;
    }

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr *)&address,
             sizeof(address)) == SOCKET_ERROR ||
        listen(server_socket, 5) == SOCKET_ERROR) {
        printf("Could not start on port %d. Stop the old server first.\n",
               PORT);
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    printf("FinGuard server running at http://127.0.0.1:%d\n", PORT);
    puts("Keep this terminal open.");

    while (1) {
        SOCKET client = accept(server_socket, NULL, NULL);
        if (client != INVALID_SOCKET) {
            handle_client(client);
            closesocket(client);
        }
    }

    closesocket(server_socket);
    WSACleanup();
    return 0;
}
