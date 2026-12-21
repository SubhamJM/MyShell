#ifndef MSH_PARSER
#define MSH_PARSER

#include <stddef.h>
#include <stdbool.h>
#include "lexer.h"

typedef struct {
    size_t argc;
    char **argv;
    char* outfile;
    char* infile;
    bool append;
} Command;

typedef struct {
    Command *cmds;
    size_t count;
    bool background;
} Pipeline;


bool parse_tokens(const Token *tokens, size_t len_tokens, Pipeline *out_pipeline);
void free_pipeline(Pipeline *pipeline);



#endif
