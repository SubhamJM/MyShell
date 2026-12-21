#ifndef MSH_LEXER
#define MSH_LEXER

#include <stddef.h>
// ENUMS AND STRUCTS for lexing
typedef enum {
    TOK_WORD,
    TOK_PIPE,
    TOK_REDIR_IN,
    TOK_REDIR_OUT,
    TOK_REDIR_APPEND,
    TOK_EOF,
    TOK_BACKGROUND
} TokenType ;

typedef struct {
    TokenType type;
    char* value;
} Token;

typedef enum {
    STATE_NORMAL,
    STATE_SINGLE_QUOTE,
    STATE_DOUBLE_QUOTE
} State;

Token *lex(const char *line, size_t *out_count);
void free_tokens(Token *tokens, size_t count);

#endif
