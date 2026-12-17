#include <endian.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "builtin.h"

#define PATH_MAX 4096


bool is_builtin(const char *name) {
    if (name == NULL) {
        return false;
    }
    return strcmp(name, "cd") == 0 ||
           strcmp(name, "pwd") == 0 ||
           strcmp(name, "exit") == 0 ||
           strcmp(name, "export") == 0 ||
           strcmp(name, "unset") == 0 ||
           strcmp(name, "help") == 0;
}

static int builtin_cd(const Command *cmd) {
    if (cmd->argc > 2) {
        fprintf(stderr, "cd: too many arguments\n");
        return 1;
    }

    const char *path = (cmd->argc == 1) ? getenv("HOME") : cmd->argv[1];
    if (path == NULL) {
        fprintf(stderr, "cd: HOME not set\n");
        return 1;
    }

    if (chdir(path) != 0) {
        perror("cd");
        return 1;
    }
    return 0;
}

static int builtin_pwd() {
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("pwd");
        return 1;
    }
    printf("%s\n", cwd);
    return 0;
}

static int builtin_exit(const Command *cmd) {
    int exit_code = 0;
    if (cmd->argc > 1) {
        exit_code = atoi(cmd->argv[1]);
    }
    exit(exit_code);
}

static int builtin_export(const Command *cmd) {
    if (cmd->argc < 2) {
        fprintf(stderr, "export: missing argument\n");
        return 1;
    }

    for (size_t i = 1; i < cmd->argc; i++) {
        char *arg = cmd->argv[i];
        char *equal_sign = strchr(arg, '=');
        if (equal_sign == NULL) {
            fprintf(stderr, "export: invalid argument: %s\n", arg);
            return 1;
        }

        *equal_sign = '\0'; 
        const char *name = arg;
        const char *value = equal_sign + 1;

        if (setenv(name, value, 1) != 0) {
            equal_sign[0] = '='; 
            perror("export");
            return 1;
        }
        equal_sign[0] = '='; 
    }
    return 0;
}

static int builtin_unset(const Command *cmd) {
    if (cmd->argc < 2) {
        fprintf(stderr, "unset: missing argument\n");
        return 1;
    }

    for (size_t i = 1; i < cmd->argc; i++) {
        const char *name = cmd->argv[i];
        if (unsetenv(name) != 0) {
            perror("unset");
            return 1;
        }
    }
    return 0;
}

static int builtin_help() {
    printf("Built-in commands:\n");
    printf("  cd [dir]       Change the current directory to 'dir'.\n");
    printf("  pwd            Print the current working directory.\n");
    printf("  exit [code]    Exit the shell with an optional exit code.\n");
    printf("  export VAR=VAL Set an environment variable.\n");
    printf("  unset VAR      Unset an environment variable.\n");
    return 0;
}


int execute_builtin(const Command *cmd){
    if (cmd == NULL || cmd->argv == NULL || cmd->argc == 0 || cmd->argv[0] == NULL){ return 1; }
    
    const char *name = cmd->argv[0];

    if (strcmp(name, "cd") == 0){
        return builtin_cd(cmd);
    }

    if (strcmp(name, "pwd") == 0){
        return builtin_pwd();
    }

    if (strcmp(name, "exit") == 0){
        return builtin_exit(cmd);
    }

    if (strcmp(name, "export") == 0){
        return builtin_export(cmd);
    }

    if (strcmp(name, "unset") == 0){
        return builtin_unset(cmd);
    }

    if (strcmp(name, "help") == 0){
        return builtin_help();
    }

    return 1;
}


