#ifndef my_http_response_h
#define my_http_response_h

#include <stdlib.h>

const char *respond(const char *request, char *response, size_t size, int fd);

#endif
