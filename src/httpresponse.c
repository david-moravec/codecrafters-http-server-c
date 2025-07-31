#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "httprequest.h"
#include "httpresponse.h"

static const char *process_post_response(HTTPRequest request, char *response,
                                         size_t size) {
  Token request_target = request.target;
  char request_target_null_terminated[request_target.length + 1];
  memcpy(request_target_null_terminated, request_target.start,
         request_target.length);
  request_target_null_terminated[request_target.length] = 0;

  if (memcmp(request_target.start, "/files", 6) == 0) {
    const char *file_path = request_target_null_terminated + 7;
    FILE *fp;
    fp = fopen(file_path, "a");
    fprintf(fp, "%.*s", (int)request.body.length, request.body.start);
    fclose(fp);
    sprintf(response, "HTTP/1.1 201 Created\r\n\r\n");
  }

  return response;
}

static const char *process_get_response(HTTPRequest request, char *response,
                                        size_t size) {
  Token request_target = request.target;
  char request_target_null_terminated[request_target.length + 1];
  memcpy(request_target_null_terminated, request_target.start,
         request_target.length);
  request_target_null_terminated[request_target.length] = 0;

  if (request_target.length == 1 && *request_target.start == '/') {
    sprintf(response, "HTTP/1.1 200 OK\r\n\r\n");
  } else if (memcmp(request_target.start, "/echo", 5) == 0) {
    const char *echoed = request_target_null_terminated + 6;
    sprintf(response,
            "HTTP/1.1 200 OK\r\nContent-Type: "
            "text/plain\r\nContent-Length: %lu\r\n\r\n%s",
            strlen(echoed), echoed);
  } else if (memcmp(request_target.start, "/files", 6) == 0) {
    const char *file_path = request_target_null_terminated + 7;
    FILE *f;
    f = fopen(file_path, "r");
    if (f == NULL) {
      return response;
    }
    fseek(f, 0L, SEEK_END);
    int size = ftell(f);
    rewind(f);
    char buffer[size + 1];
    fread(buffer, sizeof(char), size, f);
    buffer[size] = 0;
    sprintf(response,
            "HTTP/1.1 200 OK\r\nContent-Type: "
            "application/octet-stream\r\nContent-Length: %d\r\n\r\n%s",
            size, buffer);
  } else if (memcmp(request_target.start, "/user-agent",
                    request_target.length) == 0) {
    Token user_agent = request.user_agent;
    sprintf(response,
            "HTTP/1.1 200 OK\r\nContent-Type: "
            "text/plain\r\nContent-Length: %lu\r\n\r\n%s",
            user_agent.length, user_agent.start);
  }

  return response;
}

const char *respond(const char *request, char *response, size_t size, int fd) {
  HTTPRequest http_request = parse_request(request);
  const char *resp = "HTTP/1.1 404 Not Found\r\n\r\n";
  memcpy(response, resp, strlen(resp));

  response[strlen(resp)] = 0;

  switch (http_request.type.type) {
  case GET:
    return process_get_response(http_request, response, size);
    break;
  case POST:
    return process_post_response(http_request, response, size);
    break;
  default:
    resp = "HTTP/1.1 Could not parse reqest\r\n\r\n";
    break;
  }

  close(fd);
  return response;
}
