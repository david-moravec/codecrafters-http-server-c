
#ifndef my_http_request_h
#define my_http_request_h

#include <stdio.h>

#include "httptokenizer.h"

typedef enum { HTTPGet, HTTPCorrupted } HTTPRequestType;

typedef struct {
  HTTPRequestType type;
  Token user_agent;
  union {
    Token request_target;
  };
} HTTPRequest;

HTTPRequest parse_request(const char *request);

#endif
