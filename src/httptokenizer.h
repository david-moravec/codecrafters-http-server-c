#ifndef my_http_tokenizer_h
#define my_http_tokenizer_h

#include <stdio.h>

typedef enum {
  GET,
  POST,
  STR,
  UNDEF,
  COLON,
  ASTERISK,
  FORWARD_SLASH,
  CONTENT_TYPE,
  CONTENT_LENGTH,
  URL_PATH,
  NUMBER,
  END,
  HOST,
  HOST_ADDRESS,
  HTTP,
  ACCEPT,
  USER_AGENT,
  USER_AGENT_ADDRESS,
} TokenType;

typedef struct {
  TokenType type;
  const char *start;
  size_t length;
} Token;

typedef struct {
  Token type;
  Token request_target;
  Token host;
  Token user_agent;
  Token accept;
  Token content_type;
  Token content_length;
  char *request_body;
} HTTPRequest;

HTTPRequest tokenize_request(const char *request);
void init_http_request(HTTPRequest* request);

#endif
