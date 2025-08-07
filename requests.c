#include "requests.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINELEN 1024
#define BUFLEN  8192

static void compute_message(char *message, const char *line) {
    strcat(message, line);
    strcat(message, "\r\n");
}

char *compute_get_request(const char *host,
                          const char *url,
                          const char *query_params,
                          char       **cookies,
                          int          cookies_count,
                          const char  *jwt) {
    char *message = calloc(BUFLEN, 1);
    char line[LINELEN];

    if (query_params) {
        snprintf(line, LINELEN, "GET %s?%s HTTP/1.1", url, query_params);
    } else {
        snprintf(line, LINELEN, "GET %s HTTP/1.1", url);
    }
    compute_message(message, line);

    snprintf(line, LINELEN, "Host: %s", host);
    compute_message(message, line);

    if (cookies && cookies_count > 0) {
        strcpy(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++) {
            strncat(line, cookies[i], LINELEN - strlen(line) - 1);
            if (i < cookies_count - 1) strncat(line, "; ", LINELEN - strlen(line) - 1);
        }
        compute_message(message, line);
    }

    if (jwt) {
        snprintf(line, LINELEN, "Authorization: Bearer %s", jwt);
        compute_message(message, line);
    }

    compute_message(message, "");

    return message;
}

char *compute_post_request(const char *host,
                           const char *url,
                           const char *content_type,
                           const char *body,
                           char       **cookies,
                           int          cookies_count,
                           const char  *jwt) {
    char *message = calloc(BUFLEN, 1);
    char line[LINELEN];

    snprintf(line, LINELEN, "POST %s HTTP/1.1", url);
    compute_message(message, line);

    snprintf(line, LINELEN, "Host: %s", host);
    compute_message(message, line);

    snprintf(line, LINELEN, "Content-Type: %s", content_type);
    compute_message(message, line);

    size_t body_len = strlen(body ? body : "");

    snprintf(line, LINELEN, "Content-Length: %zu", body_len);
    compute_message(message, line);

    if (cookies && cookies_count > 0) {
        strcpy(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++) {
            strncat(line, cookies[i], LINELEN - strlen(line) - 1);
            if (i < cookies_count - 1) strncat(line, "; ", LINELEN - strlen(line) - 1);
        }
        compute_message(message, line);
    }

    if (jwt) {
        snprintf(line, LINELEN, "Authorization: Bearer %s", jwt);
        compute_message(message, line);
    }

    compute_message(message, "");
    if (body_len > 0) {
        strcat(message, body);
    }

    return message;
}

//PUT
char *compute_put_request(const char *host,
                          const char *url,
                          const char *content_type,
                          const char *body,
                          char       **cookies,
                          int          cookies_count,
                          const char  *jwt) {
   char *message = calloc(BUFLEN, 1);
    char line[LINELEN];

    snprintf(line, LINELEN, "PUT %s HTTP/1.1", url);
    compute_message(message, line);

    snprintf(line, LINELEN, "Host: %s", host);
    compute_message(message, line);

    snprintf(line, LINELEN, "Content-Type: %s", content_type);
    compute_message(message, line);

    size_t body_len = strlen(body ? body : "");

    snprintf(line, LINELEN, "Content-Length: %zu", body_len);
    compute_message(message, line);

    if (cookies && cookies_count > 0) {
        strcpy(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++) {
            strncat(line, cookies[i], LINELEN - strlen(line) - 1);
            if (i < cookies_count - 1) strncat(line, "; ", LINELEN - strlen(line) - 1);
        }
        compute_message(message, line);
    }

    if (jwt) {
        snprintf(line, LINELEN, "Authorization: Bearer %s", jwt);
        compute_message(message, line);
    }

    compute_message(message, "");
    if (body_len > 0) {
        strcat(message, body);
    }

    return message;
}

//DELETE
char *compute_delete_request(const char *host,
                             const char *url,
                             char       **cookies,
                             int          cookies_count,
                             const char  *jwt) {
    char *message = calloc(BUFLEN, 1);
    char line[LINELEN];

    snprintf(line, LINELEN, "DELETE %s HTTP/1.1", url);
    compute_message(message, line);

    snprintf(line, LINELEN, "Host: %s", host);
    compute_message(message, line);

    if (cookies && cookies_count > 0) {
        strcpy(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++) {
            strncat(line, cookies[i], LINELEN - strlen(line) - 1);
            if (i + 1 < cookies_count) strncat(line, "; ", LINELEN - strlen(line) - 1);
        }
        compute_message(message, line);
    }

    if (jwt) {
        snprintf(line, LINELEN, "Authorization: Bearer %s", jwt);
        compute_message(message, line);
    }

    compute_message(message, "");
    return message;
}

