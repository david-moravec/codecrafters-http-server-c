
#ifndef my_http_request_h
#define my_http_request_h

#include <stdio.h>

typedef enum {
  GET,
  POST,
  PATH,
  HOST,
  USER_AGENT,
  ACCEPT,
  ACCEPT_ENCODING,
  HTTP_VERSION,
  CONTENT_TYPE,
  CONTENT_LENGTH,
  CONNECTION,
  BODY,
  UNDEF,
} TokenType;

typedef struct {
  TokenType type;
  const char *start;
  size_t length;
} Token;

typedef struct {
  Token type;
  Token target;
  Token http_version;
  Token host;
  Token user_agent;
  Token accept;
  Token accept_encoding;
  Token content_type;
  Token content_length;
  Token connection;
  Token body;
} HTTPRequest;

HTTPRequest parse_request(const char *request);

#endif
