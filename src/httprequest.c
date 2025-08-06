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

static char peek_next(Scanner *scanner) {
  if (is_at_end(scanner))
    return '\0';
  return scanner->current[1];
}

static bool match_rn(Scanner *scanner) {
  bool rn_matched = peek(scanner) == '\r' && peek_next(scanner) == '\n';

  if (rn_matched) {
    advance(scanner);
    advance(scanner);
  }

  return rn_matched;
}

static void skip_whitespace(Scanner *scanner) {
  for (;;) {
    switch (peek(scanner)) {
    case ' ':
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
  scanner->start = scanner->current;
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
  scanner->start = scanner->current;
  while (is_path_symbol(peek(scanner))) {
    advance(scanner);
  }

  return PATH;
}

static TokenType http_version(Scanner *scanner) {
  scanner->start = scanner->current;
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

  while (is_path_symbol(peek(scanner)) || peek(scanner) == ' ' ||
         peek(scanner) == ',') {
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
  return header_specifier(scanner, "Accept-Encoding", ACCEPT_ENCODING);
}

static TokenType content_type_specifier(Scanner *scanner) {
  return header_specifier(scanner, "Content-Type", CONTENT_TYPE);
}

static TokenType content_length_specifier(Scanner *scanner) {
  return header_specifier(scanner, "Content-Length", CONTENT_LENGTH);
}

static TokenType connection_specifier(Scanner *scanner) {
  return header_specifier(scanner, "Connection", CONNECTION);
}

static TokenType request_body_specifier(Scanner *scanner) {
  scanner->start = scanner->current;

  while (!is_at_end(scanner)) {
    advance(scanner);
  }

  return BODY;
}

static TokenType determine_header(Scanner *scanner) {
  TokenType result;
  scanner->start = scanner->current;

  if (match_rn(scanner)) {
    return request_body_specifier(scanner);
  }

  switch (scanner->start[0]) {
  case 'H':
    result = host_address(scanner);
    break;
  case 'U':
    result = user_agent_address(scanner);
    break;
  case 'A': {
    result = accept_specifier(scanner);
    if (result == UNDEF) {
      result = accept_encoding_specifier(scanner);
    }
    break;
  }
  case 'C': {
    result = content_type_specifier(scanner);
    if (result == UNDEF) {
      result = content_length_specifier(scanner);
    }
    if (result == UNDEF) {
      result = connection_specifier(scanner);
    }
    break;
  }
  default:
    result = UNDEF;
  }

  return result;
}

static Token create_token(Scanner *scanner,
                          TokenType (*determine_type)(Scanner *)) {
  Token token;
  token.type = determine_type(scanner);
  token.start = scanner->start;
  token.length = scanner->current - scanner->start;
  match_rn(scanner);
  return token;
}

void init_http_request(HTTPRequest *request) {
  request->type = TOKEN_UNDEF;
  request->target = TOKEN_UNDEF;
  request->host = TOKEN_UNDEF;
  request->user_agent = TOKEN_UNDEF;
  request->accept = TOKEN_UNDEF;
  request->accept_encoding = TOKEN_UNDEF;
  request->content_type = TOKEN_UNDEF;
  request->content_length = TOKEN_UNDEF;
  request->connection = TOKEN_UNDEF;
  request->body = TOKEN_UNDEF;
}

HTTPRequest parse_request(const char *request_str) {
  Scanner scanner;
  scanner.start = request_str;
  scanner.current = request_str;

  HTTPRequest request;
  init_http_request(&request);

  request.type = create_token(&scanner, create_type_token);
  skip_whitespace(&scanner);
  request.target = create_token(&scanner, normal_path);
  skip_whitespace(&scanner);
  request.http_version = create_token(&scanner, http_version);

  while (!is_at_end(&scanner)) {
    Token token = create_token(&scanner, determine_header);

    switch (token.type) {
    case HOST:
      request.host = token;
      break;
    case USER_AGENT:
      request.user_agent = token;
      break;
    case ACCEPT:
      request.accept = token;
      break;
    case ACCEPT_ENCODING:
      request.accept_encoding = token;
      break;
    case CONTENT_TYPE:
      request.content_type = token;
      break;
    case CONTENT_LENGTH:
      request.content_length = token;
      break;
    case CONNECTION:
      request.connection = token;
      break;
    case BODY:
      request.body = token;
      break;
    default:
      printf("Unsupported request token type\n");
      return request;
    }
  }

  return request;
}
