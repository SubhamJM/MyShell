#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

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
    char *line = NULL;

    do {
        printf("msh> ");
        fflush(stdout);
        line = msh_read_line();
        if (!line){
            break;
        }
        if (strcmp("exit", line) == 0){
            free(line);
            line = NULL;
            break;
        } else{
            printf("echo: %s\n", line);
        }
        free(line);
    } while (line && strcmp("exit", line) != 0);

    free(line);
    
}


