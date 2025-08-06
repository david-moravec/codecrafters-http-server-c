#ifndef my_http_response_h
#define my_http_response_h

#include <stdlib.h>
#include <stdbool.h>

const char *respond(const char *request, char *response_buff, size_t buffsize, int fd, size_t* response_length, bool* keep_connection_open);

#endif
