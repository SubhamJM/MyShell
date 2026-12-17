#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "shell.h"
#include "lexer.h"
#include "parser.h"
#include "executor.h"

// TOKEN to corresponding string converter
static const char *tok_name(TokenType type) {
    switch (type) {
        case TOK_WORD:         return "WORD";
        case TOK_PIPE:         return "PIPE";
        case TOK_REDIR_IN:     return "REDIR_IN";
        case TOK_REDIR_OUT:    return "REDIR_OUT";
        case TOK_REDIR_APPEND: return "REDIR_APPEND";
        case TOK_EOF:          return "EOF";
    }
    return "UNKNOWN";
}


// checking if line was blnk:
bool is_blank(const char *line){
    for (size_t i = 0; line[i] != '\0'; i++){
        if (line[i] != ' ' && line[i] != '\t'){
            return false;
        }
    }

    return true;
}

// debugging_print
void debug_print(const Token *tokens, size_t count){
    for (size_t i = 0; i < count; i++){
        printf("[%zu]. %s", i, tok_name(tokens[i].type));
        if (tokens[i].value){
            printf(" %s", tokens[i].value);
        }
        printf("\n");
    } 
}


// Helper function to readline from user
char *msh_read_line(){
    char *line = NULL;
    ssize_t nread;
    size_t cap = 0;
    
    nread = getline(&line, &cap, stdin);
    if (nread == -1){
        free(line);
        return NULL;
    }
    if (nread > 0 && line[nread - 1] == '\n'){
        line[nread - 1] = '\0';
    }
    
    return line;
}

void msh_loop(void){
    for (;;){
        char *cwd = getcwd(NULL, 0);
        if (cwd){
            printf("%s\nmsh> ", cwd);
            free(cwd);
        } else {
            perror("getcwd");
        }
        fflush(stdout);
        char *line = msh_read_line();
        if (!line){
            break;
        }

        if (is_blank(line)){
            free(line);
            continue;
        }

        size_t count = 0;
        Token *tokens = lex(line, &count);
        if (!tokens) {
            free(line);
            continue;
        }


        Pipeline pipeline = {.count = 0};
        if (!parse_tokens(tokens, count, &pipeline)){
            free_tokens(tokens, count);
            free(line);
            continue;
        }

        (void) execute_pipeline(&pipeline);

        free_pipeline(&pipeline);
        free_tokens(tokens, count);
        free(line);

        printf("\n");
    } 
    
}


