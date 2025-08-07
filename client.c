#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "helpers.h"
#include "requests.h"
#include "parson.h" 
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <math.h>


#define HOST "63.32.125.183"
#define PORT 8081

#define MAX_INPUT 256
#define COOKIE_LEN 1024
#define JWT_LEN 1024

char *session_cookie = NULL;
char *jwt_token = NULL;

void clear_session() {
    if (session_cookie) {
        free(session_cookie);
        session_cookie = NULL;
    }
    if (jwt_token) {
        free(jwt_token);
        jwt_token = NULL;
    }
}

void print_success(const char *message) {
    printf("SUCCESS: 200 - OK - %s\n", message);
}

void print_error(const char *message) {
    printf("ERROR: %s\n", message);
}

//LOGIN ADMIN
void handle_login_admin() {
    char username[MAX_INPUT], password[MAX_INPUT];

    printf("username="); scanf("%s", username);
    printf("password="); scanf("%s", password);

    if (strchr(username, ' ') || strchr(password, ' ')) {
        print_error("Username si parola contin spatiu");
        return;
    }

    JSON_Value *root = json_value_init_object();
    JSON_Object *obj = json_value_get_object(root);
    json_object_set_string(obj, "username", username);
    json_object_set_string(obj, "password", password);
    char *body = json_serialize_to_string(root);

    char *request = compute_post_request(
        HOST, "/api/v1/tema/admin/login", "application/json",
        body, NULL, 0, NULL
    );

    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        char *cookie_start = strstr(response, "Set-Cookie: ");
        if (cookie_start) {
            cookie_start += strlen("Set-Cookie: ");
            char *cookie_end = strchr(cookie_start, ';');
            if (cookie_end) {
                session_cookie = strndup(cookie_start, cookie_end - cookie_start);
            }
        }
        print_success("Admin autentificat cu succes");
    } else if (strstr(response, "401 Unauthorized")) {
        print_error("Credentiale gresite");
    } else if (strstr(response, "400 Bad Request")) {
        print_error("Cerere invalida");
    } else {
        print_error("Autentificare admin esuata");
    }

    json_free_serialized_string(body);
    json_value_free(root);
    free(request);
    free(response);
}

//LOGOUT ADMIN
void handle_logout_admin() {
    if (!session_cookie) {
        print_error("Nu esti logat ca admin");
        return;
    }

    char *cookies[] = {session_cookie};
    char *request = compute_get_request(HOST, "/api/v1/tema/admin/logout", NULL,
                                        cookies, 1, NULL);
    int sockfd = open_connection((char *)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        print_success("Admin delogat");
        clear_session();
    } else {
        print_error("Delogare esuata");
    }

    free(request);
    free(response);
}

//LOGIN USER
void handle_user_login() {
    char admin_username[MAX_INPUT], username[MAX_INPUT], password[MAX_INPUT];

    printf("admin_username="); scanf("%s", admin_username);
    printf("username="); scanf("%s", username);
    printf("password="); scanf("%s", password);

    if (strchr(admin_username, ' ') || strchr(username, ' ') || strchr(password, ' ')) {
        print_error("Câmpurile nu trebuie să conțină spații.");
        return;
    }

    JSON_Value *root = json_value_init_object();
    JSON_Object *obj = json_value_get_object(root);
    json_object_set_string(obj, "admin_username", admin_username);
    json_object_set_string(obj, "username", username);
    json_object_set_string(obj, "password", password);
    char *body = json_serialize_to_string(root);

    char *request = compute_post_request(HOST, "/api/v1/tema/user/login",
                                         "application/json", body, NULL, 0, NULL);
    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        char *cookie_start = strstr(response, "Set-Cookie: ");
        if (cookie_start) {
            cookie_start += strlen("Set-Cookie: ");
            char *cookie_end = strchr(cookie_start, ';');
            if (cookie_end) {
                session_cookie = strndup(cookie_start, cookie_end - cookie_start);
            }
        }
        print_success("Autentificare reusita");
    } else if (strstr(response, "401 Unauthorized")) {
        print_error("Credentiale gresite");
    } else if (strstr(response, "403 Forbidden")) {
        print_error("Reautentificare necesara");
    } else if (strstr(response, "404 Not Found")) {
        print_error("Utilizator inexistent");
    } else {
        print_error("Eroare necunoscuta");
        // printf("DEBUG: %s\n", response);
    }

    json_free_serialized_string(body);
    json_value_free(root);
    free(request);
    free(response);
}

//GET USERS
void handle_get_users() {
    if (!session_cookie) {
        print_error("Necesita autentificare admin");
        return;
    }

    char *cookies[] = {session_cookie};
    char *request = compute_get_request(HOST, "/api/v1/tema/admin/users", NULL,
                                        cookies, 1, NULL);
    int sockfd = open_connection((char *)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        print_success("Lista utilizatorilor");
        char *json_body = basic_extract_json_response(response);
        if (json_body) {
            JSON_Value *val = json_parse_string(json_body);
            if (val) {
                JSON_Array *users = json_object_get_array(json_value_get_object(val), "users");
                for (size_t i = 0; i < json_array_get_count(users); i++) {
                    JSON_Object *user = json_array_get_object(users, i);
                    printf("#%d %s:%s\n",
                           (int)json_object_get_number(user, "id"),
                           json_object_get_string(user, "username"),
                           json_object_get_string(user, "password"));
                }
                json_value_free(val);
            } else {
                print_error("Eroare la parsarea raspunsului JSON");
            }
        } else {
            print_error("Raspunsul nu contine continut JSON valid");
        }
    } else {
        print_error("Nu s-a putut obtine lista de utilizatori");
    }

    free(request);
    free(response);
}

void handle_add_user() {
    if (!session_cookie) {
        print_error("Necesita autentificare admin");
        return;
    }

    char username[MAX_INPUT];
    char password[MAX_INPUT];

    printf("username=");
    // golesc eventualul '\n' ramas in buffer
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
    fgets(username, sizeof(username), stdin);
    username[strcspn(username, "\n")] = '\0';

    printf("password=");
    fgets(password, sizeof(password), stdin);
    password[strcspn(password, "\n")] = '\0';
    
    if (strchr(username, ' ') || strchr(password, ' ')) {
        print_error("Username si parola nu trebuie sa contina spatii");
        return;
    }

    JSON_Value  *root = json_value_init_object();
    JSON_Object *obj  = json_value_get_object(root);
    json_object_set_string(obj, "username", username);
    json_object_set_string(obj, "password", password);
    char *body = json_serialize_to_string(root);

    char *cookies[] = { session_cookie };
    char *request = compute_post_request(
        HOST, "/api/v1/tema/admin/users",
        "application/json", body,
        cookies, 1, NULL
    );

    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "201 CREATED")) {
        print_success("Utilizator adaugat cu succes");
    } else if (strstr(response, "409 Conflict")) {
        print_error("Utilizatorul exista deja");
    } else if (strstr(response, "400 Bad Request")) {
        print_error("Cerere invalida");
    } else {
        print_error("Eroare la adaugarea utilizatorului");
    }

    json_free_serialized_string(body);
    json_value_free(root);
    free(request);
    free(response);
}

//DELETE USER
void handle_delete_user() {
    if (!session_cookie) {
        print_error("Necesita autentificare admin");
        return;
    }

    char username[MAX_INPUT];
    printf("username=");
    scanf("%s", username);

    char url[BUFLEN];
    snprintf(url, sizeof(url), "/api/v1/tema/admin/users/%s", username);

    char *cookies[] = { session_cookie };
    char *request = compute_delete_request(HOST, url, cookies, 1, NULL);
    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        print_success("Utilizator sters");
    } else if (strstr(response, "403 Forbidden")) {
        print_error("Lipsa rol admin");
    } else if (strstr(response, "404 Not Found")) {
        print_error("Username invalid");
    } else {
        print_error("Eroare la stergerea utilizatorului");
    }

    free(request);
    free(response);
}

//GET MOVIES
void handle_get_movies() {
    if (!jwt_token) {
        print_error("Este necesara logarea");
        return;
    }

    char *request = compute_get_request(HOST, "/api/v1/tema/library/movies", NULL, NULL, 0, jwt_token);
    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        print_success("Lista filmelor");

        char *json_start = basic_extract_json_response(response);
        if (!json_start) {
            print_error("Nu s-a putut extrage continutul JSON");
            free(request); free(response);
            return;
        }

        JSON_Value *val = json_parse_string(json_start);
        JSON_Object *obj = json_value_get_object(val);
        JSON_Array *movies = json_object_get_array(obj, "movies");

        for (size_t i = 0; i < json_array_get_count(movies); i++) {
            JSON_Object *m = json_array_get_object(movies, i);
            printf("#%d %s\n", (int)json_object_get_number(m, "id"),
                   json_object_get_string(m, "title"));
        }

        json_value_free(val);
    } else {
        print_error("Nu s-a putut obtine lista filmelor");
    }

    free(request);
    free(response);
}

//DELETE MOVIE
void handle_delete_movie() {
    if (!jwt_token) {
        print_error("Este necesara logarea");
        return;
    }

    char id[MAX_INPUT];
    printf("id=");
    scanf("%s", id);

    char url[BUFLEN];
    snprintf(url, BUFLEN, "/api/v1/tema/library/movies/%s", id);

    char *request = compute_delete_request(HOST, url, NULL, 0, jwt_token);
    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        print_success("Film sters cu succes");
    } else {
        print_error("Eroare la stergere film");
    }

    free(request);
    free(response);
}

//GET ACCES
void handle_get_access() {
    if (!session_cookie) {
        print_error("Este necesara logarea");
        return;
    }
    char *cookies[] = {session_cookie};
    char *request = compute_get_request(HOST, "/api/v1/tema/library/access", NULL, cookies, 1, NULL);

    int sockfd = open_connection((char *)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        char *json_start = strstr(response, "\r\n\r\n") + 4;
        JSON_Value *root = json_parse_string(json_start);
        JSON_Object *obj = json_value_get_object(root);
        const char *token = json_object_get_string(obj, "token");
        jwt_token = strdup(token);
        print_success("Acces biblioteca acordat");
        json_value_free(root);
    } else {
        print_error("Nu ai acces");
    }
    free(request);
    free(response);
}

//LOGOUT
void handle_logout() {
    if (!session_cookie) {
        printf("Este necesara logarea");
        return;
    }
    char *cookies[] = { session_cookie };
    char *req = compute_get_request(HOST, "/api/v1/tema/user/logout",
                                    NULL, cookies, 1, NULL);
    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sock, req);
    char *resp = receive_from_server(sock);
    close_connection(sock);

    if (strstr(resp, "200 OK")) {
        clear_session(); 
        print_success("Utilizator delogat\n");
    } else {
        print_error("Delogare esuata\n");
    }

    free(req);
    free(resp);
}

//ADD COLLECTION
void handle_add_collection() {
    if (!jwt_token) {
        print_error("Este necesara logarea");
        return;
    }

    char title[100];
    int num_movies, movie_ids[100];

    printf("title=");
    getchar();
    fgets(title, sizeof(title), stdin);
    title[strcspn(title, "\n")] = '\0';

    printf("num_movies=");
    if (scanf("%d", &num_movies) != 1 || num_movies < 1 || num_movies > 100) {
        print_error("Numar de filme invalid");
        while (getchar() != '\n');
        return;
    }

    for (int i = 0; i < num_movies; i++) {
        printf("movie_id[%d]=", i);
        if (scanf("%d", &movie_ids[i]) != 1) {
            print_error("ID film invalid");
            while (getchar() != '\n');
            return;
        }
    }

    JSON_Value *root = json_value_init_object();
    JSON_Object *obj = json_value_get_object(root);
    json_object_set_string(obj, "title", title);
    char *body = json_serialize_to_string(root);

    char *req = compute_post_request(
        HOST, "/api/v1/tema/library/collections",
        "application/json", body,
        NULL, 0, jwt_token
    );
    int sock = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sock, req);
    char *response = receive_from_server(sock);
    close_connection(sock);

    if (!(strstr(response, "200 OK") || strstr(response, "201 CREATED"))) {
        print_error("Eroare la crearea colectiei");
        json_free_serialized_string(body);
        json_value_free(root);
        free(req);
        free(response);
        return;
    }

    //extrag id ul
    char *json_start = strstr(response, "\r\n\r\n");
    if (!json_start) {
        print_error("Raspuns invalid de la server");
        json_free_serialized_string(body);
        json_value_free(root);
        free(req);
        free(response);
        return;
    }
    JSON_Value *pv = json_parse_string(json_start + 4);
    JSON_Object *po = json_value_get_object(pv);
    int cid = (int)json_object_get_number(po, "id");
    json_value_free(pv);

    json_free_serialized_string(body);
    json_value_free(root);
    free(req);
    free(response);

    // adaug filme in colectie
    for (int i = 0; i < num_movies; i++) {
        JSON_Value *mroot = json_value_init_object();
        JSON_Object *mobj = json_value_get_object(mroot);
        json_object_set_number(mobj, "id", movie_ids[i]);
        char *mbody = json_serialize_to_string(mroot);

        char url[BUFLEN];
        snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d/movies", cid);

        char *mreq = compute_post_request(
            HOST, url, "application/json", mbody, NULL, 0, jwt_token
        );
        int s2 = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
        send_to_server(s2, mreq);
        char *mresp = receive_from_server(s2);
        close_connection(s2);

        if (!(strstr(mresp, "200 OK") || strstr(mresp, "201 CREATED"))) {
            print_error("Eroare la adaugarea filmului");
            json_free_serialized_string(mbody);
            json_value_free(mroot);
            free(mreq);
            free(mresp);
            return;
        }

        json_free_serialized_string(mbody);
        json_value_free(mroot);
        free(mreq);
        free(mresp);
    }

    print_success("Colectie creata si filme adaugate");
}

//GET MOVIE
void handle_get_movie() {
    if (!jwt_token) {
        print_error("Este necesara logarea");
        return;
    }

    char id[MAX_INPUT];
    printf("id="); scanf("%s", id);

    char url[BUFLEN];
    snprintf(url, BUFLEN, "/api/v1/tema/library/movies/%s", id);

    char *request = compute_get_request(HOST, url, NULL, NULL, 0, jwt_token);
    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        char *json_start = strstr(response, "\r\n\r\n");
        if (!json_start) {
            print_error("Raspuns invalid");
            free(request); free(response);
            return;
        }
        JSON_Value *root = json_parse_string(json_start + 4);
        JSON_Object *obj = json_value_get_object(root);

        const char *title       = json_object_get_string(obj, "title");
        int         year        = (int)json_object_get_number(obj, "year");
        const char *description = json_object_get_string(obj, "description");

        //verific ambele variante de double si string pentru server
        JSON_Value *val = json_object_get_value(obj, "rating");
        double      rating;
        if (json_value_get_type(val) == JSONString) {
            const char *rs = json_value_get_string(val);
            rating = atof(rs);
        } else {
            rating = json_object_get_number(obj, "rating");
        }

        print_success("Detalii film");
        printf("title: %s\n",       title);
        printf("year: %d\n",        year);
        printf("description: %s\n", description);
        printf("rating: %.1f\n",    rating);

        json_value_free(root);
    } else if (strstr(response, "404 Not Found")) {
        printf("ERROR: Filmul cu id=%s nu exista!\n", id);
    } else {
        print_error("Eroare la obtinerea filmului");
    }

    free(request);
    free(response);
}

//ADD MOVIE
void handle_add_movie() {
    if (!jwt_token) {
        print_error("Este necesara logarea");
        return;
    }

    char title[100], description[256];
    int year;
    double rating;

    printf("title=");
    getchar();
    fgets(title, sizeof(title), stdin);
    title[strcspn(title, "\n")] = '\0';

    printf("year=");
    scanf("%d", &year);

    printf("description=");
    getchar();
    fgets(description, sizeof(description), stdin);
    description[strcspn(description, "\n")] = '\0';

    printf("rating=");
    if (scanf("%lf", &rating) != 1 || rating < 0 || rating > 10) {
        print_error("Rating invalid");
        return;
    }

    JSON_Value *root = json_value_init_object();
    JSON_Object *obj = json_value_get_object(root);
    json_object_set_string(obj, "title", title);
    json_object_set_number(obj, "year", year);
    json_object_set_string(obj, "description", description);
    json_object_set_number(obj, "rating", rating);
    char *body = json_serialize_to_string(root);

    char *request = compute_post_request(HOST, "/api/v1/tema/library/movies",
        "application/json", body, NULL, 0, jwt_token);

    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "201 CREATED")) {
        printf("%s", "Film adaugat");
    } else {
        print_error("Eroare la adaugarea filmului");
    }

    json_free_serialized_string(body);
    json_value_free(root);
    free(request);
    free(response);
}

//UPDATE MOVIE
void handle_update_movie() {
    if (!jwt_token) {
        print_error("Fara acces library");
        return;
    }

    int id, year;
    char title[100], description[256];
    double rating;

    printf("id=");  
    scanf("%d", &id);
    getchar();

    printf("title=");
    fgets(title, sizeof(title), stdin);
    title[strcspn(title, "\n")] = '\0';

    printf("year=");
    scanf("%d", &year);
    getchar();

    printf("description=");
    fgets(description, sizeof(description), stdin);
    description[strcspn(description, "\n")] = '\0';

    printf("rating=");
    if (scanf("%lf", &rating) != 1 || rating < 0.0 || rating > 10.0) {
        print_error("Rating invalid");
        return;
    }

    JSON_Value  *root = json_value_init_object();
    JSON_Object *obj  = json_value_get_object(root);
    json_object_set_string(obj, "title",       title);
    json_object_set_number(obj, "year",        year);
    json_object_set_string(obj, "description", description);
    json_object_set_number(obj, "rating",      rating);

    char *body = json_serialize_to_string(root);
    printf("DEBUG: JSON Body: %s\n", body);

    char url[BUFLEN];
    snprintf(url, sizeof(url), "/api/v1/tema/library/movies/%d", id);

    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    char *request = compute_put_request(
        HOST, url,
        "application/json",
        body, NULL, 0,
        jwt_token
    );
    send_to_server(sockfd, request);

    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK")) {
        print_success("Film actualizat");
    } else if (strstr(response, "403 Forbidden")) {
        print_error("Nu ai acces la library");
    } else if (strstr(response, "404 Not Found")) {
        print_error("ID invalid. Filmul nu exista");
    } else if (strstr(response, "400 Bad Request")) {
        print_error("Date invalide sau incomplete");
    } else {
        print_error("Eroare necunoscuta la actualizarea filmului");
    }

    json_free_serialized_string(body);
    json_value_free(root);
    free(request);
    free(response);
    close_connection(sockfd);
}

//GET COLLECTIONS
void handle_get_collections() {
    if (!jwt_token) {
        print_error("Este necesara logarea");
        return;
    }

    char *request = compute_get_request(HOST, "/api/v1/tema/library/collections",
                                        NULL, NULL, 0, jwt_token);

    int sockfd = open_connection((char *)HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        print_success("Lista colectiilor");

        char *json_start = strstr(response, "\r\n\r\n");
        if (!json_start) {
            print_error("Raspuns invalid de la server");
            free(request); free(response);
            return;
        }

        json_start += 4;
        JSON_Value *val = json_parse_string(json_start);
        if (!val || json_value_get_type(val) != JSONObject) {
            print_error("Eroare la parsarea JSON");
            if (val) json_value_free(val);
            free(request); free(response);
            return;
        }

        JSON_Object *root_obj = json_value_get_object(val);
        JSON_Array *collections = json_object_get_array(root_obj, "collections");

        if (!collections) {
            print_error("Raspunsul nu contine colectii");
            json_value_free(val);
            free(request); free(response);
            return;
        }

        for (size_t i = 0; i < json_array_get_count(collections); i++) {
            JSON_Object *obj = json_array_get_object(collections, i);
            int id = (int)json_object_get_number(obj, "id");
            const char *title = json_object_get_string(obj, "title");
            printf("#%d: %s\n", id, title);
        }

        json_value_free(val);
    } else {
        print_error("Nu s-a putut obtine lista colectiilor");
    }

    free(request);
    free(response);
}


//GET COLLECTION
void handle_get_collection() {
    if (!jwt_token) {
        print_error("Este necesara logarea");
        return;
    }

    char id[MAX_INPUT];
    printf("id="); scanf("%s", id);

    char url[BUFLEN];
    snprintf(url, BUFLEN, "/api/v1/tema/library/collections/%s", id);

    char *request = compute_get_request(HOST, url, NULL, NULL, 0, jwt_token);
    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        print_success("Detalii colectie");

        char *json_start = strstr(response, "\r\n\r\n");
        if (!json_start) {
            print_error("Raspuns invalid");
            free(request); free(response);
            return;
        }

        JSON_Value *val = json_parse_string(json_start + 4);
        if (!val || json_value_get_type(val) != JSONObject) {
            print_error("Eroare la parsarea raspunsului JSON.");
            if (val) json_value_free(val);
            free(request); free(response);
            return;
        }

        JSON_Object *obj = json_value_get_object(val);
        const char *title = json_object_get_string(obj, "title");
        const char *owner = json_object_get_string(obj, "owner");

        printf("title: %s\n", title);
        printf("owner: %s\n", owner);

        JSON_Array *movies = json_object_get_array(obj, "movies");
        if (movies) {
            for (size_t i = 0; i < json_array_get_count(movies); i++) {
                JSON_Object *movie = json_array_get_object(movies, i);
                int movie_id = (int)json_object_get_number(movie, "id");
                const char *movie_title = json_object_get_string(movie, "title");
                printf("#%d: %s\n", movie_id, movie_title);
            }
        }

        json_value_free(val);
    } else {
        print_error("ID invalid sau acces refuzat");
    }

    free(request);
    free(response);
}

//DELETE COLLECTION
void handle_delete_collection() {
    if (!jwt_token) {
        print_error("Este necesara logarea");
        return;
    }

    char id[MAX_INPUT];
    printf("id=");
    scanf("%s", id);

    char url[BUFLEN];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%s", id);

    char *request = compute_delete_request(HOST, url, NULL, 0, jwt_token);
    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "200 OK")) {
        print_success("Colectie stearsa");
    } else {
        print_error("Eroare la stergere colectie");
    }

    free(request);
    free(response);
}

//ADD MOVIE TO COLLECTION
void handle_add_movie_to_collection() {
    if (!jwt_token) {
        print_error("Este necesara logarea");
        return;
    }

    char collection_id[MAX_INPUT], movie_id[MAX_INPUT];
    printf("collection_id="); scanf("%s", collection_id);
    printf("movie_id="); scanf("%s", movie_id);

    JSON_Value *root = json_value_init_object();
    JSON_Object *obj = json_value_get_object(root);
    json_object_set_number(obj, "id", atoi(movie_id));
    char *body = json_serialize_to_string(root);

    char url[BUFLEN];
    snprintf(url, BUFLEN, "/api/v1/tema/library/collections/%s/movies", collection_id);

    char *request = compute_post_request(HOST, url, "application/json", body,
                                         NULL, 0, jwt_token);
    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

    if (strstr(response, "201 CREATED")) {
        print_success("Film adaugat in colectie");
    } else {
        print_error("Eroare la adaugarea filmului");
    }

    json_free_serialized_string(body);
    json_value_free(root);
    free(request); free(response);
}

//DELETE MOVIE FROM COLLECTION
void handle_delete_movie_from_collection() {
    if (!jwt_token) {
        print_error("Este necesara logarea");
        return;
    }
    char collection_id[MAX_INPUT], movie_id[MAX_INPUT];
    printf("collection_id="); scanf("%s", collection_id);
    printf("movie_id="); scanf("%s", movie_id);

    char url[BUFLEN];
    snprintf(url, BUFLEN, "/api/v1/tema/library/collections/%s/movies/%s",
             collection_id, movie_id);

    char *request = compute_delete_request(HOST, url, NULL, 0, jwt_token);
    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    close_connection(sockfd);

   if (strstr(response, "200 OK")) {
        print_success("Film sters din colectie");
    } else {
        print_error("Eroare la stergere film din colectie");
    }

    free(request);
    free(response);
}


int main() {
    char command[MAX_INPUT];

    while (1) {
        scanf("%s", command);

        if (strcmp(command, "login_admin") == 0) {
            handle_login_admin();
        } else if (strcmp(command, "add_user") == 0) {
            handle_add_user();
        } else if (strcmp(command, "get_users") == 0) {
            handle_get_users();
        } else if (strcmp(command, "delete_user") == 0) {
            handle_delete_user();
        } else if (strcmp(command, "logout_admin") == 0) {
            handle_logout_admin();
        } else if (strcmp(command, "login") == 0) {
            handle_user_login();
        } else if (strcmp(command, "get_access") == 0) {
            handle_get_access();
        } else if (strcmp(command, "get_movies") == 0) {
            handle_get_movies();
        } else if (strcmp(command, "get_movie") == 0) {
            handle_get_movie();
        } else if (strcmp(command, "add_movie") == 0) {
            handle_add_movie();
        } else if (strcmp(command, "delete_movie") == 0) {
            handle_delete_movie();
        } else if (strcmp(command, "update_movie") == 0) {
            handle_update_movie();
        } else if (strcmp(command, "get_collections") == 0) {
            handle_get_collections();
        } else if (strcmp(command, "get_collection") == 0) {
            handle_get_collection();
        } else if (strcmp(command, "add_collection") == 0) {
            handle_add_collection();
        } else if (strcmp(command, "delete_collection") == 0) {
            handle_delete_collection();
        }  else if (strcmp(command, "delete_movie_from_collection") == 0) {
            handle_delete_movie_from_collection();
        }   else if (strcmp(command, "add_movie_to_collection") == 0) {
            handle_add_movie_to_collection();
        } else if (strcmp(command, "logout") == 0) {
            handle_logout();
        } else if (strcmp(command, "exit") == 0) {
            break;
        } else {
            printf("Comandă necunoscută.\n");
        }
    }

    clear_session();
    return 0;
}
