#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "httptokenizer.h"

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
static bool is_url_symbol(char c) {
  return is_alpha(c) || is_numeric(c) || c == '?' || c == '=' || c == '/' ||
         c == '.' || c == '_';
}
static bool is_alphanumeric(char c) { return is_alpha(c) || is_numeric(c); }
static bool is_host_address_symbol(char c) {
  return is_alphanumeric(c) || c == ':';
}

static TokenType check_keyword(Scanner *scanner, size_t start_check_at,
                               size_t to_check_count, const char *rest_of_kw,
                               TokenType kw) {
  if (scanner->current - scanner->start == start_check_at + to_check_count &&
      memcmp(scanner->start + start_check_at, rest_of_kw, to_check_count) ==
          0) {
    return kw;
  }

  return STR;
}

static TokenType literal(Scanner *scanner) {
  while (is_alpha(peek(scanner))) {
    advance(scanner);
  }

  switch (scanner->start[0]) {
  case 'A':
    return check_keyword(scanner, 1, 5, "ccept", ACCEPT);
  case 'C':
    if (memcmp(&scanner->start[0], "Content-", 8)) {
      switch (scanner->start[8]) {
      case 'L':
        return check_keyword(scanner, 9, 5, "ength", CONTENT_LENGTH);
      case 'T':
        return check_keyword(scanner, 9, 3, "ype", CONTENT_TYPE);
      }
    }
  case 'G':
    return check_keyword(scanner, 1, 2, "ET", GET);
  case 'H':
    switch (scanner->start[1]) {
    case 'T':
      return check_keyword(scanner, 2, 2, "TP", HTTP);
    case 'o':
      return check_keyword(scanner, 2, 2, "st", HOST);
    }
  case 'P':
    return check_keyword(scanner, 1, 3, "OST", POST);
  case 'U':
    return check_keyword(scanner, 1, 9, "ser-Agent", USER_AGENT);

  default:
    return STR;
  }
}

static TokenType number(Scanner *scanner) {
  while (is_numeric(peek(scanner))) {
    advance(scanner);
  }

  if (peek(scanner) == '.') {
    advance(scanner);
    while (is_numeric(peek(scanner))) {
      advance(scanner);
    }
  }

  return NUMBER;
}

static TokenType url_path(Scanner *scanner) {
  while (is_url_symbol(peek(scanner))) {
    advance(scanner);
  }

  return URL_PATH;
}

static TokenType host_address(Scanner *scanner) {
  while (is_host_address_symbol(peek(scanner))) {
    advance(scanner);
  }

  return HOST_ADDRESS;
}

static TokenType user_agent_address(Scanner *scanner) {
  while (is_url_symbol(peek(scanner))) {
    advance(scanner);
  }

  return USER_AGENT_ADDRESS;
}

static TokenType determine_type(Scanner *scanner) {
  skip_whitespace(scanner);
  scanner->start = scanner->current;

  if (is_alpha(peek(scanner))) {
    if (second_last_token_type == HOST) {
      return host_address(scanner);
    } else if (second_last_token_type == USER_AGENT) {
      return user_agent_address(scanner);
    }
    return literal(scanner);
  }

  if (is_numeric(peek(scanner))) {
    return number(scanner);
  }

  switch (advance(scanner)) {
  case ':':
    return COLON;
  case '*':
    return ASTERISK;
  case '/':
    if (last_token_type == GET) {
      return url_path(scanner);
    }
    return FORWARD_SLASH;
  }

  return UNDEF;
};

static Token token_end() {
  Token eof;
  eof.start = 0;
  eof.length = 1;
  eof.type = END;

  return eof;
}

static Token create_token(Scanner *scanner) {
  Token token;
  token.type = determine_type(scanner);
  token.start = scanner->start;
  token.length = scanner->current - scanner->start;
  return token;
}

#define TOKEN_UNDEF (Token){.type = UNDEF, .length = 1, .start = 0}

void init_http_request(HTTPRequest *request) {
  request->type = TOKEN_UNDEF;
  request->request_target = TOKEN_UNDEF;
  request->host = TOKEN_UNDEF;
  request->user_agent = TOKEN_UNDEF;
  request->accept = TOKEN_UNDEF;
  request->content_type = TOKEN_UNDEF;
  request->content_length = TOKEN_UNDEF;
  request->request_body = 0;
}

HTTPRequest tokenize_request(const char *request_str) {
  Scanner scanner;
  scanner.start = request_str;
  scanner.current = request_str;

  Token tokens[100];
  int i = 0;

  while (!is_at_end(&scanner)) {
    tokens[i] = create_token(&scanner);
    second_last_token_type = last_token_type;
    last_token_type = tokens[i].type;
    i++;
  }

  Token *result = (Token *)malloc(sizeof(Token) * (i + 1));
  memcpy(result, tokens, sizeof(Token) * i);
  result[i] = token_end();

  return result;
}
