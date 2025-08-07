#ifndef REQUESTS_H
#define REQUESTS_H

// GET cu cookie-uri şi/sau JWT
char *compute_get_request(const char *host,
                          const char *url,
                          const char *query_params,
                          char       **cookies,
                          int          cookies_count,
                          const char  *jwt);

// POST cu body JSON, cookie-uri şi/sau JWT
char *compute_post_request(const char *host,
                           const char *url,
                           const char *content_type,
                           const char *body,
                           char       **cookies,
                           int          cookies_count,
                           const char  *jwt);

// PUT (similar POST)
char *compute_put_request(const char *host,
                          const char *url,
                          const char *content_type,
                          const char *body,
                          char       **cookies,
                          int          cookies_count,
                          const char  *jwt);

// DELETE fără body, cu cookie-uri şi/sau JWT
char *compute_delete_request(const char *host,
                             const char *url,
                             char       **cookies,
                             int          cookies_count,
                             const char  *jwt);



#endif // REQUESTS_H
