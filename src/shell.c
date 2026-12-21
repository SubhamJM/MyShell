#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <signal.h>

#include <readline/readline.h>
#include <readline/history.h>

#include "shell.h"
#include "lexer.h"
#include "parser.h"
#include "executor.h"

// -----------------------------------------------------------------------------
// Shell input
// -----------------------------------------------------------------------------

bool is_blank(const char *line){
    for (size_t i = 0; line[i] != '\0'; i++){
        if (line[i] != ' ' && line[i] != '\t'){
            return false;
        }
    }

    return true;
}

// Read a command using GNU Readline.
char *msh_read_line(void){
    return readline("msh> ");
}

// -----------------------------------------------------------------------------
// Command completion and PATH scanning
// -----------------------------------------------------------------------------

static const char *builtins[] = {
    "cd",
    "pwd",
    "exit",
    "export",
    "unset",
    "help",
    NULL
};

static char **external_commands = NULL;
static size_t external_count = 0;
static size_t external_capacity = 0;

static bool add_external_command(const char *name){
    if (external_count >= external_capacity){
        size_t new_capacity = (external_capacity == 0) ? 16 : external_capacity * 2;
        char **new_commands = realloc(external_commands, new_capacity * sizeof(char *));
        if (!new_commands){
            perror("realloc");
            return false;
        }
        external_commands = new_commands;
        external_capacity = new_capacity;
    }

    external_commands[external_count] = strdup(name);
    if (!external_commands[external_count]){
        perror("strdup");
        return false;
    }
    external_count++;
    return true;
}

static void scan_path(void){
    const char *path_env = getenv("PATH");
    if (!path_env){
        fprintf(stderr, "msh: PATH environment variable not set\n");
        return;
    }

    char *path_copy = strdup(path_env);
    if (!path_copy){
        perror("strdup");
        return;
    }

    char *token = strtok(path_copy, ":");
    while (token){
        DIR *directory = opendir(token);
        if (directory){
            struct dirent *entry;
            while ((entry = readdir(directory)) != NULL){
                char full_path[4096];
                snprintf(full_path, sizeof(full_path), "%s/%s", token, entry->d_name);
                struct stat file_info;
                if (stat(full_path, &file_info) == 0 && S_ISREG(file_info.st_mode) && access(full_path, X_OK) == 0){
                    add_external_command(entry->d_name);
                }
            }
            closedir(directory);
        } else {
            perror(token);
        }

        token = strtok(NULL, ":");
    }

    free(path_copy);
}

static char *command_generator(const char *text, int state){
    static size_t builtin_index;
    static size_t external_index;
    static size_t len;

    if (state == 0){
        builtin_index = 0;
        external_index = 0;
        len = strlen(text);
    }

    while (builtins[builtin_index]){
        const char *name = builtins[builtin_index];
        builtin_index++;
        if (strncmp(name, text, len) == 0){
            return strdup(name);
        }
    }

    while (external_index < external_count){
        const char *name = external_commands[external_index];
        external_index++;
        if (strncmp(name, text, len) == 0){
            return strdup(name);
        }
    }

    return NULL;
}

static char **msh_completion(const char *text, int start, int end){
    (void)end; // suppress unused parameter warning
    if (start == 0){
        return rl_completion_matches(text, command_generator);
    }
    return NULL;
}

// -----------------------------------------------------------------------------
// Background process reaping and signal notifications
// -----------------------------------------------------------------------------

static volatile sig_atomic_t child_changed = 0;

static void handle_sigchld(int signo){
    (void)signo; // suppress unused parameter warning
    child_changed = 1;
}

static void reap_background_processes(void){
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0){
        if (WIFEXITED(status)){
            printf("[Process %d exited with status %d]\n", pid, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)){
            printf("[Process %d terminated by signal %d]\n", pid, WTERMSIG(status));
        }
    }
}

static int msh_event_hook(void){
    if (child_changed){
        child_changed = 0;
        reap_background_processes();
    }
    return 0;
}

// -----------------------------------------------------------------------------
// Main shell loop
// -----------------------------------------------------------------------------

void msh_loop(void){
    // Initialize history and completion.
    const char *home = getenv("HOME");
    char history_path[4096];

    snprintf(history_path, sizeof(history_path), "%s/.msh_history", home);

    using_history();
    rl_attempted_completion_function = msh_completion;
    rl_variable_bind("show-all-if-ambiguous", "on");
    rl_variable_bind("menu-complete-display-prefix", "on");
    rl_bind_key('\t', rl_menu_complete);
    read_history(history_path);

    scan_path();

    // Register child process notifications.
    struct sigaction sa = {0};
    sa.sa_handler = handle_sigchld;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;

    if (sigaction(SIGCHLD, &sa, NULL) == -1){
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    struct sigaction sa_int = {0};
    sa_int.sa_handler = SIG_IGN;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = SA_RESTART;

    if (sigaction(SIGINT, &sa_int, NULL) == -1){
        perror("sigaction");
        exit(EXIT_FAILURE);
    }

    rl_event_hook = msh_event_hook;

    // Read, parse, and execute commands.
    for (;;){
        reap_background_processes();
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
        // Record the command in history.
        add_history(line);
        write_history(history_path);

        // Tokenize the command line.
        size_t count = 0;
        Token *tokens = lex(line, &count);
        if (!tokens) {
            free(line);
            continue;
        }

        // Parse and execute the pipeline.
        Pipeline pipeline = {.count = 0};
        if (!parse_tokens(tokens, count, &pipeline)){
            free_tokens(tokens, count);
            free(line);
            continue;
        }

        (void) execute_pipeline(&pipeline);

        // Release the command data.
        free_pipeline(&pipeline);
        free_tokens(tokens, count);
        free(line);

        printf("\n");
    }
}
