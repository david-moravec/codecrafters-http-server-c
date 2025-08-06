#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <zlib.h>

#include "httprequest.h"
#include "httpresponse.h"

int compress_to_gzip(const char *input, int input_size, Byte *output,
                     int output_size) {
  z_stream zs;
  zs.next_in = (Bytef *)input;
  zs.avail_in = input_size;
  zs.total_in = 0;
  zs.next_out = output;
  zs.avail_out = output_size;
  zs.total_out = 0;
  zs.zalloc = Z_NULL;
  zs.opaque = Z_NULL;
  zs.zfree = Z_NULL;

  deflateInit2(&zs, Z_BEST_COMPRESSION, Z_DEFLATED, 15 + 16, 8,
               Z_DEFAULT_STRATEGY);
  deflate(&zs, Z_FINISH);
  deflateEnd(&zs);
  return zs.total_out;
}

static const char *
construct_html_response(const char *status, const char *connection_status,
                        const char *content_type, int content_length,
                        const char *content_encoding, const char *content,
                        Byte *compressed_content, char *response_buff,
                        size_t buffsize, size_t *response_length) {
  memset(response_buff, 0, buffsize);
  snprintf(response_buff, buffsize, "HTTP/1.1 %s\r\n", status);

  if (connection_status != NULL) {
    char buff[1024];
    sprintf(buff, "Connection: %s\r\n", connection_status);
    strcat(response_buff, buff);
  }
  if (content_type != NULL) {
    char buff[1024];
    sprintf(buff, "Content-Type: %s\r\n", content_type);
    strcat(response_buff, buff);
  }
  if (content_length > 0) {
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
  *response_length = strlen(response_buff);
  if (content != NULL) {
    if (compressed_content != NULL) {
      memcpy(response_buff + *response_length, compressed_content,
             content_length);
    } else {
      strcat(response_buff, content);
    }
  }
  (*response_length) += content_length;

  return response_buff;
}

static const char *process_post_response(HTTPRequest request,
                                         char *response_buff, size_t buffsize,
                                         size_t *response_length) {
  Token request_target = request.target;
  char request_target_null_terminated[request_target.length + 1];
  memcpy(request_target_null_terminated, request_target.start,
         request_target.length);
  request_target_null_terminated[request_target.length] = 0;

  const char *status = "404 Not Found";
  int content_length = 0;
  const char *content_type = NULL;
  const char *content_encoding = NULL;
  const char *connection_status = NULL;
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

  if (request.connection.type != UNDEF) {
    Token connection = request.connection;
    char connection_str[connection.length + 1];
    memcpy(connection_str, connection.start, connection.length);
    connection_str[connection.length] = 0;
    connection_status = connection_str;
  }

  return construct_html_response(
      status, connection_status, content_type, content_length, content_encoding,
      content, NULL, response_buff, buffsize, response_length);
}

static const char *process_get_response(HTTPRequest request,
                                        char *response_buff, size_t buffsize,
                                        size_t *response_length) {
  Token request_target = request.target;
  char request_target_null_terminated[request_target.length + 1];
  memcpy(request_target_null_terminated, request_target.start,
         request_target.length);
  request_target_null_terminated[request_target.length] = 0;

  const char *status = "200 OK";
  int content_length = 0;
  const char *content_type = NULL;
  const char *content = NULL;
  const char *content_encoding = NULL;
  const char *connection_status = NULL;
  char file_buffer[buffsize];
  Byte compressed_buffer[buffsize];
  Byte *compressed_content = NULL;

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
        content_length = compress_to_gzip(content, strlen(content),
                                          compressed_buffer, buffsize);
        compressed_content = compressed_buffer;
        break;
      }
      split = strtok(NULL, ", ");
    }
  }
  char connection_str[16];

  if (request.connection.type != UNDEF) {
    Token connection = request.connection;
    memcpy(connection_str, connection.start, connection.length);
    connection_str[connection.length] = 0;
    connection_status = connection_str;
  }

  return construct_html_response(
      status, connection_status, content_type, content_length, content_encoding,
      content, compressed_content, response_buff, buffsize, response_length);
}

const char *respond(const char *request, char *response_buff, size_t buffsize,
                    int fd, size_t *response_length,
                    bool *keep_connection_open) {
  HTTPRequest http_request = parse_request(request);
  const char *resp = "HTTP/1.1 404 Not Found\r\n\r\n";
  memcpy(response_buff, resp, strlen(resp));
  *response_length = strlen(resp);

  response_buff[strlen(resp)] = 0;

  if (http_request.connection.type != UNDEF) {
    if (memcmp(http_request.connection.start, "close", 5) == 0) {
      *keep_connection_open = false;
    }
  }

  switch (http_request.type.type) {
  case GET:
    return process_get_response(http_request, response_buff, buffsize,
                                response_length);
    break;
  case POST:
    return process_post_response(http_request, response_buff, buffsize,
                                 response_length);
    break;
  default:
    break;
  }

  return response_buff;
}
