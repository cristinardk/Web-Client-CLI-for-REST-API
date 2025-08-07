# Tema 3

- Aplicatia implementeaza un client Web in C care comunica cu un server REST API, folosind metode HTTP precum GET, POST, PUT, DELETE. Aplicatia acopera functionalitati legate de autentificare (admin/user), gestionare utilizatori, manipulare filme si colectii, si acces la resurse protejate prin cookie-uri si token JWT.
- Acesta are ca principiu modelul clasic “client-server”, in care clientul trimite un request, iar serverul un response.
- M-am folosit de scheletul din laboratorul 9
- Am folosit parson pentru parsarea JSON

### compute_get_request

Aceasta functie genereaza o cerere de tip GET. Este folosita pentru a extrage date de la server, fara a trimite un body.


Parametri:

host: Numele domeniului

url: Resursa ceruta

query_params: Parametrii URL-ului

cookies: Lista de cookie-uri

cookies_count: Numarul de cookie-uri din lista

jwt: Token JWT pentru autorizare

### compute_post_request
Functia genereaza o cerere POST, folosita pentru a trimite date catre server, cum ar fi pentru autentificare, adaugare filme, utilizatori sau colectii.

Parametri suplimentari:

content_type: Tipul datelor trimise (ex: "application/json")

body: Corpul cererii (ex: un obiect JSON)

### compute_put_request
Functia genereaza o cerere PUT, folosita pentru a actualiza complet o resursa existenta pe server. Este similara cu POST, dar semnifica o operatie de modificare.

### compute_delete_request
Descriere:
Functia creeaza o cerere DELETE, care este folosita pentru a sterge o resursa specificata de client de pe server.

### Structura generala
- Autentificare: ca admin sau utilizator

- Gestionare utilizatori: adaugare, stergere, listare

- Gestionare filme: adaugare, stergere, actualizare, vizualizare

- Gestionare colectii: creare, stergere, adaugare/stergere filme din colectii

handle_login_admin() : Autentifica un admin cu username si password. La succes, salveaza cookie-ul de sesiune.

handle_logout_admin(): Delogheaza un admin si sterge cookie-ul de sesiune.

handle_user_login(): Autentifica un utilizator folosind numele unui admin. Salveaza cookie-ul de sesiune.

handle_logout(): Delogheaza utilizatorul. Sterge token-ul si cookie-ul.

handle_get_access(): Obtine acces la biblioteca (filme/colectii). Daca autentificarea a fost cu succes, primeste un JWT salvat local.

handle_get_users(): Afiseaza toti utilizatorii din sistem. Disponibil doar pentru admini autentificati.

handle_add_user(): Adauga un utilizator nou cu username si parola.

handle_delete_user(): Sterge un utilizator dupa username.

handle_get_movies(): Afiseaza lista de filme din biblioteca. Necesita JWT.

handle_get_movie(): Afiseaza detalii despre un film dupa ID (titlu, an, descriere, rating). La aceasta functie am tratat ratingul ca fiind ori double, ori string pentru a indeplini formatul serverului

handle_add_movie(): Adauga un film nou (titlu, an, descriere, rating).

handle_update_movie(): Actualizeaza informatiile unui film existent dupa ID. 

handle_delete_movie(): Sterge un film dupa ID.

handle_get_collections(): Afiseaza toate colectiile existente. Fiecare colectie contine un ID si un titlu.

handle_get_collection(): Afiseaza detalii despre o colectie (titlu, proprietar, filme incluse).

handle_add_collection(): Creeaza o colectie noua si adauga mai multe filme in ea. Se extrage ID-ul colectiei creat pentru a adauga filmele.

handle_delete_collection(): Sterge o colectie dupa ID.

handle_add_movie_to_collection(): Adauga un film intr-o colectie existenta.

handle_delete_movie_from_collection(): Sterge un film dintr-o colectie existenta.

### Logica de implementare de baza in client.c

#### Construirea cererii
– Se apelează compute_<METHOD>_request(...) (GET, POST, PUT, DELETE) pentru a genera șirul HTTP complet (start-line, headere, eventual body).

#### Deschiderea conexiunii TCP
– open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0) deschide un socket si se conecteaza la server

#### Trimiterea cererii
– send_to_server(sockfd, request) transmite cererea HTTP prin socket

#### Primirea raspunsului
– receive_from_server(sockfd) citeste tot raspunsul intr-un buffer

#### Închiderea conexiunii
– close_connection(sockfd) elibereaza socket-ul

#### Procesarea raspunsului
– Se cauta codul de stare in buffer (strstr(response, "200 OK"))
– Pentru JSON:

basic_extract_json_response(response) izoleaza corpul JSON

json_parse_string(...) → JSON_Object/JSON_Array → parson pentru extragerea valorilor

#### Gestionarea autentificarii
– Daca raspunsul include header-ul Set-Cookie, se extrage si se salveaza session_cookie
– Pentru acces la library, dupa get_access se extrage token-ul JWT din JSON si se salveaza in jwt_token

#### Curatare memorie
– Eliberare request, response, JSON_Value si string-uri auxiliare (body JSON)

Fiecare handler aplica astfel același sablon: construieste cererea → deschide socket → trimite → primeste raspunsul → inchide conexiunea → parseaza si actioneaza pe baza status-code-ului si continutului.

