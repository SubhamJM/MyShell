#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "shell.h"
#include "lexer.h"
#include "parser.h"
#include "executor.h"



// checking if line was blnk:
bool is_blank(const char *line){
    for (size_t i = 0; line[i] != '\0'; i++){
        if (line[i] != ' ' && line[i] != '\t'){
            return false;
        }
    }

    return true;
}



// Helper function to readline from user
char *msh_read_line(){
   return readline("msh> ");
}

void msh_loop(void){
    
    const char *home = getenv("HOME");
    char history_path[4096];

    snprintf(history_path, sizeof(history_path), "%s/.msh_history", home);

    using_history();
    read_history(history_path);

    for (;;){
        char *cwd = getcwd(NULL, 0);
        if (cwd){
            printf("%s\n", cwd);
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
        // Add the line to the history
        add_history(line);
        write_history(history_path);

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


