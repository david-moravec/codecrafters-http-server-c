#ifndef my_http_tokenizer_h
#define my_http_tokenizer_h

#include <stdio.h>

typedef enum {
  GET,
  STR,
  UNDEF,
  COLON,
  ASTERISK,
  FORWARD_SLASH,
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

Token *tokenize_request(const char *request);

#endif
