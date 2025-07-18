#include <stdio.h>
#include <stdlib.h>

#include "httprequest.h"
#include "httptokenizer.h"

HTTPRequest parse_request(const char *request) {
  Token *tokens = tokenize_request(request);
  HTTPRequest http_request;

  switch (tokens[0].type) {
  case GET:
    http_request.type = HTTPGet;
    http_request.request_target = tokens[1];
    break;
  default:
    http_request.type = HTTPCorrupted;
    printf("Error parsing request %s", request);
  }

  free(tokens);

  return http_request;
}
