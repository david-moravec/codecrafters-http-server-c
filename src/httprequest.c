#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "httprequest.h"

#define TOKEN_UNDEF (Token){.type = UNDEF, .length = 1, .start = 0}

static TokenType last_token_type = UNDEF;
static TokenType second_last_token_type = UNDEF;

typedef struct {
  const char *start;
  const char *current;
} Scanner;

static char peek(Scanner *scanner) { return *scanner->current; };
static char advance(Scanner *scanner) {
  scanner->current++;
  return scanner->current[-1];
}
static char advance_by(Scanner *scanner, size_t offset) {
  scanner->current = scanner->current + offset;
  return scanner->current[-1];
}
static bool match(Scanner *scanner, char c) {
  if (peek(scanner) == c) {
    advance(scanner);
    return true;
  }
  return false;
}
static bool is_at_end(Scanner *scanner) { return peek(scanner) == '\0'; }
static void skip_whitespace(Scanner *scanner) {
  for (;;) {
    switch (peek(scanner)) {
    case ' ':
    case '\n':
    case '\r':
      advance(scanner);
      break;
    default:
      return;
    }
  }
}
static bool is_alpha(char c) {
  return c >= 'a' && c <= 'z' || c >= 'A' && c <= 'Z' || c == '-';
}

static bool is_numeric(char c) { return c >= '0' && c <= '9'; }

static bool is_alphanumeric(char c) { return is_alpha(c) || is_numeric(c); }

static bool is_path_symbol(char c) {
  return is_alphanumeric(c) || c == '?' || c == '=' || c == '/' || c == '.' ||
         c == '_' || c == ':' || c == '*';
}

static TokenType check_keyword(Scanner *scanner, size_t start_check_at,
                               size_t to_check_count, const char *rest_of_kw,
                               TokenType kw) {
  if (scanner->current - scanner->start == start_check_at + to_check_count &&
      memcmp(scanner->start + start_check_at, rest_of_kw, to_check_count) ==
          0) {
    return kw;
  }

  return UNDEF;
}

static TokenType check_header(Scanner *scanner, const char *header_str,
                              TokenType header_token) {
  int len = strlen(header_str);
  if (memcmp(scanner->start, header_str, len) == 0 &&
      scanner->current - scanner->start == len) {
    return header_token;
  }

  return UNDEF;
}

static TokenType create_type_token(Scanner *scanner) {
  while (is_alpha(peek(scanner))) {
    advance(scanner);
  }
  switch (scanner->start[0]) {
  case 'G':
    return check_keyword(scanner, 1, 2, "ET", GET);
  case 'P':
    return check_keyword(scanner, 1, 3, "OST", POST);
  default:
    printf("Unsupported HTTP request type \n%s", scanner->start);
    return UNDEF;
  }
}

static TokenType normal_path(Scanner *scanner) {
  while (is_path_symbol(peek(scanner))) {
    advance(scanner);
  }

  return PATH;
}

static TokenType http_version(Scanner *scanner) {
  while (is_path_symbol(peek(scanner))) {
    advance(scanner);
  }

  return HTTP_VERSION;
}

static TokenType header_specifier(Scanner *scanner, const char *header_str,
                                  TokenType header_token) {
  while (is_alpha(peek(scanner))) {
    advance(scanner);
  }
  TokenType result = check_header(scanner, header_str, header_token);

  if (result == UNDEF) {
    return result;
  }

  if (!match(scanner, ':')) {
    printf("Expected ':'\n");
  }
  skip_whitespace(scanner);

  // Discards the unnecessary header 'Header: ' portion
  scanner->start = scanner->current;

  while (is_path_symbol(peek(scanner))) {
    advance(scanner);
  }

  return result;
}

static TokenType host_address(Scanner *scanner) {
  return header_specifier(scanner, "Host", HOST);
}

static TokenType user_agent_address(Scanner *scanner) {
  return header_specifier(scanner, "User-Agent", USER_AGENT);
}

static TokenType accept_specifier(Scanner *scanner) {
  return header_specifier(scanner, "Accept", ACCEPT);
}

static TokenType accept_encoding_specifier(Scanner *scanner) {
  printf("\n\n\n%s", scanner->start);
  return header_specifier(scanner, "Accept-Encoding", ACCEPT_ENCODING);
}

static TokenType content_type_specifier(Scanner *scanner) {
  return header_specifier(scanner, "Content-Type", CONTENT_TYPE);
}

static TokenType content_length_specifier(Scanner *scanner) {
  return header_specifier(scanner, "Content-Length", CONTENT_LENGTH);
}

static TokenType request_body_specifier(Scanner *scanner) {
  while (!is_at_end(scanner)) {
    advance(scanner);
  }

  return BODY;
}

static TokenType determine_header(Scanner *scanner) {
  switch (scanner->start[0]) {
  case 'H':
    return host_address(scanner);
  case 'U':
    return user_agent_address(scanner);
  case 'A': {
    TokenType result = accept_specifier(scanner);
    return result == UNDEF ? accept_encoding_specifier(scanner) : result;
  }
  case 'C': {
    TokenType result = content_type_specifier(scanner);
    return result == UNDEF ? content_length_specifier(scanner) : result;
  }
  default:
    return UNDEF;
  }
}

static Token create_token(Scanner *scanner,
                          TokenType (*determine_type)(Scanner *)) {
  scanner->start = scanner->current;
  Token token;
  token.type = determine_type(scanner);
  token.start = scanner->start;
  token.length = scanner->current - scanner->start;
  skip_whitespace(scanner);
  return token;
}

void init_http_request(HTTPRequest *request) {
  request->type = TOKEN_UNDEF;
  request->target = TOKEN_UNDEF;
  request->host = TOKEN_UNDEF;
  request->user_agent = TOKEN_UNDEF;
  request->accept = TOKEN_UNDEF;
  request->content_type = TOKEN_UNDEF;
  request->content_length = TOKEN_UNDEF;
  request->body = TOKEN_UNDEF;
}

HTTPRequest parse_request(const char *request_str) {
  Scanner scanner;
  scanner.start = request_str;
  scanner.current = request_str;

  HTTPRequest request;
  init_http_request(&request);

  request.type = create_token(&scanner, create_type_token);
  request.target = create_token(&scanner, normal_path);
  request.http_version = create_token(&scanner, http_version);
  request.host = create_token(&scanner, determine_header);
  request.user_agent = create_token(&scanner, determine_header);
  request.accept = create_token(&scanner, determine_header);
  request.accept_encoding = create_token(&scanner, determine_header);
  request.content_type = create_token(&scanner, determine_header);
  request.content_length = create_token(&scanner, determine_header);
  request.body = create_token(&scanner, request_body_specifier);

  return request;
}
