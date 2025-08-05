#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "httprequest.h"
#include "httpresponse.h"

static const char *
construct_html_response(const char *status, const char *content_type,
                        int content_length, const char *content_encoding,
                        const char *content, char *response_buff,
                        size_t buffsize) {
  snprintf(response_buff, buffsize, "HTTP/1.1 %s\r\n", status);

  if (content_type != NULL) {
    char buff[1024];
    sprintf(buff, "Content-Type: %s\r\n", content_type);
    strcat(response_buff, buff);
  }
  if (content_length >= 0) {
    char buff[1024];
    sprintf(buff, "Content-Length: %d\r\n", content_length);
    strcat(response_buff, buff);
  }
  if (content_encoding != NULL) {
    char buff[1024];
    sprintf(buff, "Content-Encoding: %s\r\n", content_encoding);
    strcat(response_buff, buff);
  }
  strcat(response_buff, "\r\n");
  if (content != NULL) {
    strcat(response_buff, content);
  }

  return response_buff;
}

static const char *process_post_response(HTTPRequest request,
                                         char *response_buff, size_t buffsize) {
  Token request_target = request.target;
  char request_target_null_terminated[request_target.length + 1];
  memcpy(request_target_null_terminated, request_target.start,
         request_target.length);
  request_target_null_terminated[request_target.length] = 0;

  const char *status = "404 Not Found";
  int content_length = -1;
  const char *content_type = NULL;
  const char *content_encoding = NULL;
  const char *content = NULL;

  if (memcmp(request_target.start, "/files", 6) == 0) {
    const char *file_path = request_target_null_terminated + 7;
    FILE *fp;
    fp = fopen(file_path, "a");
    if (fp != NULL) {
      fprintf(fp, "%.*s", (int)request.body.length, request.body.start);
      fclose(fp);
      status = "201 Created";
    }
  }

  return construct_html_response(status, content_type, content_length,
                                 content_encoding, content, response_buff,
                                 buffsize);
}

static const char *process_get_response(HTTPRequest request,
                                        char *response_buff, size_t buffsize) {
  Token request_target = request.target;
  char request_target_null_terminated[request_target.length + 1];
  memcpy(request_target_null_terminated, request_target.start,
         request_target.length);
  request_target_null_terminated[request_target.length] = 0;

  const char *status = "200 OK";
  int content_length = -1;
  const char *content_type = NULL;
  const char *content = NULL;
  const char *content_encoding = NULL;
  char file_buffer[buffsize];

  if (request_target.length == 1 && *request_target.start == '/') {
  } else if (memcmp(request_target.start, "/echo", 5) == 0) {
    const char *echoed = request_target_null_terminated + 6;
    content_type = "text/plain";
    content_length = strlen(echoed);
    content = echoed;
  } else if (memcmp(request_target.start, "/files", 6) == 0) {
    const char *file_path = request_target_null_terminated + 7;
    FILE *f;
    f = fopen(file_path, "r");
    if (f == NULL) {
      return response_buff;
    }
    fseek(f, 0L, SEEK_END);
    int size = ftell(f);
    rewind(f);
    fread(file_buffer, sizeof(char), size, f);
    file_buffer[size] = 0;

    content_type = "application/octet-stream";
    content_length = size;
    content = file_buffer;
  } else if (memcmp(request_target.start, "/user-agent",
                    request_target.length) == 0) {
    Token user_agent = request.user_agent;
    content_type = "text/plain";
    content_length = user_agent.length;
    content = user_agent.start;
  } else {
    status = "404 Not Found";
  }

  if (request.accept_encoding.type != UNDEF) {
    Token encoding = request.accept_encoding;
    char encoding_terminated[encoding.length + 1];
    memcpy(encoding_terminated, encoding.start, encoding.length);
    encoding_terminated[encoding.length] = 0;
    char *split;
    split = strtok(encoding_terminated, ", ");
    while (split) {
      if (memcmp(split, "gzip", 4) == 0 && strlen(split) == 4) {
        char buff[5];
        memset(buff, 0, 5);
        memcpy(buff, split, 4);
        content_encoding = buff;
        break;
      }
      split = strtok(NULL, ", ");
    }
  }

  return construct_html_response(status, content_type, content_length,
                                 content_encoding, content, response_buff,
                                 buffsize);
}

const char *respond(const char *request, char *response_buff, size_t buffsize,
                    int fd) {
  HTTPRequest http_request = parse_request(request);
  const char *resp = "HTTP/1.1 404 Not Found\r\n\r\n";
  memcpy(response_buff, resp, strlen(resp));

  response_buff[strlen(resp)] = 0;

  switch (http_request.type.type) {
  case GET:
    return process_get_response(http_request, response_buff, buffsize);
    break;
  case POST:
    return process_post_response(http_request, response_buff, buffsize);
    break;
  default:
    break;
  }

  close(fd);
  return response_buff;
}
