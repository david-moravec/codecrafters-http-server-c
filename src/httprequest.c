#include <stdio.h>
#include <stdlib.h>

#include "httprequest.h"
#include "httptokenizer.h"

#define TOKEN_UNDEF (Token){.type = UNDEF, .length = 1, .start = 0}

HTTPRequest parse_request(const char *request) {
  Token *tokens = tokenize_request(request);
  HTTPRequest http_request;

  http_request.type = HTTPCorrupted;
  http_request.user_agent = TOKEN_UNDEF;
  http_request.request_target = TOKEN_UNDEF;

  switch (tokens[0].type) {
  case GET:
    http_request.type = HTTPGet;
    http_request.request_target = tokens[1];
    break;
  default:
    http_request.type = HTTPCorrupted;
    printf("Error parsing request %s", request);
  }

  int i = 1;
  Token token = tokens[i];

  while (token.type != END) {
    switch (token.type) {
    case USER_AGENT_ADDRESS:
      http_request.user_agent = token;
      break;
    default:
      break;
    }

    i++;
    token = tokens[i];
  }

  free(tokens);

  return http_request;
}
