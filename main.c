#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define LSH_RL_BUFFER 1024
#define LSH_TOK_BUFFER 64
#define DELIM " \t\n\r\a"

char *lsh_read_line(void){
    int buffersize = LSH_RL_BUFFER;
    int position = 0;
    char *buffer = malloc(sizeof(char)*buffersize);
    
    int c;

    if (!buffer){
        fprintf(stderr, "lsh: allocation error\n");
        exit(EXIT_FAILURE);
    }

    while (1){
        c = getchar();

        if (c == EOF || c == '\n'){
            buffer[position] = '\0';
            return buffer;
        }
        else{
            buffer[position] = c;
        }
        position++;

        if (position >= buffersize){
            buffersize += LSH_RL_BUFFER;
            buffer = realloc(buffer, buffersize);
            if (!buffer){
                fprintf(stderr, "lsh: allocation error\n");
                exit(EXIT_FAILURE);

            }
        }

    }

}

char **lsh_split_line(char *line){
    int buffersize = LSH_TOK_BUFFER;
    int position = 0;
    char **tokens = malloc(buffersize*sizeof(char*));
    char *token;

    if (!tokens){
        fprintf(stderr, "lsh: allocation error\n");
        exit(EXIT_FAILURE);
    }

    token = strtok(line, DELIM);

    while (token){
        tokens[position] = token;
        position++;

        if (position >= buffersize){
            buffersize += LSH_TOK_BUFFER;
            tokens = realloc(tokens, buffersize*sizeof(char*));
            if (!tokens){
                fprintf(stderr, "lsh: allocation error\n");
                exit(EXIT_FAILURE);       

            }
        }

        token = strtok(NULL, DELIM);
        
    }
    tokens[position] = NULL;
    return tokens;
}


int lsh_launch(char **args){
    pid_t pid, wpid;
    int status;


    pid = fork();
    if (pid < 0){
        // error in forking
        perror("lsh");
    } else if (pid == 0){
        // child process
        if (execvp(args[0], args) == -1){
            perror("lsh");
        }
        exit(EXIT_FAILURE);
    }

    else{
        // parent process
        do{
            wpid = waitpid(pid, &status, WUNTRACED);

        } while(!WIFEXITED(status) && !WIFSIGNALED(status));
    }


    return 1;
}

// BUILTIN functions because these are not something that should be run in a child process

int lsh_cd(char **args);
int lsh_help(char **args);
int lsh_exit(char **args);

char *builtin_str[] = {
    "cd",
    "help",
    "exit"
};


int (*builtin_func[])(char **) = {
    &lsh_cd,
    &lsh_help,
    &lsh_exit
};

int lsh_num_builtins(){
    return sizeof(builtin_str)/sizeof(char*);
}

int lsh_cd(char **args){
    if (args[0] == NULL){
        fprintf(stderr, "Expected arguments to \"cd\"\n");

    } else{
        if (chdir(args[1]) != 0){
            perror("lsh");
        }
    }

    return 1;
}


int lsh_help(char **args){
    int i;
    printf("Subham's LSH\n");
    printf("Type program names and arguments, and hit enter.\n");
    printf("The following are built in:\n");

    for (i = 0; i < lsh_num_builtins(); i++) {
        printf("  %s\n", builtin_str[i]);
    }

    printf("Use the man command for information on other programs.\n");
    return 1;
}

int lsh_exit(char **args){
    return 0;
}


// executing a command function:
int lsh_execute(char **args){
    int i;
    if (args[0] == NULL){
        return 1;
    }
    for (i = 0; i < lsh_num_builtins(); i++){
        if (strcmp(args[0], builtin_str[i]) == 0){
            return (*builtin_func[i])(args);
        }
    }

    return lsh_launch(args);
}


void lsh_loop(){
    char *line;
    char **args;
    int status;

    do {
        printf("shell> ");

        line = lsh_read_line();
        args = lsh_split_line(line);
        status = lsh_execute(args);

        free(line);
        free(args);


    } while (status);
}

int main(int argc, char **argv){


    lsh_loop();


    return EXIT_SUCCESS;
}
