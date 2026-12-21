#define _POSIX_C_SOURCE 200809L

#include "executor.h"
#include "parser.h"
#include "builtin.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>


static void close_all_pipes(int (*pipes)[2], size_t num_pipelines){
    if (!pipes || num_pipelines == 0){
        return;
    }

    for (size_t i = 0; i < num_pipelines; i++){
        if (pipes[i][0] >= 0){
            close(pipes[i][0]);
            pipes[i][0] = -1;
        }
        if (pipes[i][1] >= 0){
            close(pipes[i][1]);
            pipes[i][1] = -1;
        }
    }
}


static void setup_child_io(const Command *cmd, size_t idx, size_t cmd_count, int (*pipes)[2]){
    size_t pipe_size = (cmd_count > 0) ? cmd_count-1 : 0;

    if (idx > 0){
        if (dup2(pipes[idx-1][0], STDIN_FILENO) < 0){
            perror("msh");
            close_all_pipes(pipes, pipe_size);
            _exit(1);
        }
    }

    if (idx + 1 < cmd_count){
        if (dup2(pipes[idx][1], STDOUT_FILENO) < 0){
            perror("msh");
            close_all_pipes(pipes, pipe_size);
            _exit(1);
        }
    }

    if (cmd->infile){
        int in_fd = open(cmd->infile, O_RDONLY);
        if (in_fd < 0){
            perror("msh");
            close_all_pipes(pipes, pipe_size);
            _exit(1);
        }
        if (dup2(in_fd, STDIN_FILENO) < 0){
            perror("msh");
            close(in_fd);
            close_all_pipes(pipes, pipe_size);
            _exit(1);
        }
        close(in_fd);
    }

    if (cmd->outfile){
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        int out_fd = open(cmd->outfile, flags, 0644);
        if (out_fd < 0){
            perror("msh");
            close_all_pipes(pipes, pipe_size);
            _exit(1);
        }
        if (dup2(out_fd, STDOUT_FILENO) < 0){
            perror("msh");
            close(out_fd);
            close_all_pipes(pipes, pipe_size);
            _exit(1);
        }
        close(out_fd);
    }

    close_all_pipes(pipes, pipe_size);

}



int execute_pipeline(const Pipeline *pipeline){
    if (!pipeline || pipeline->count == 0) return 0;

    if (!pipeline->background && pipeline->count == 1 && pipeline->cmds[0].argv != NULL && is_builtin(pipeline->cmds[0].argv[0])){
        return execute_builtin(&pipeline->cmds[0]);
    }

    size_t cmd_count = pipeline->count;
    size_t num_pipelines = cmd_count-1;
    int (*pipes)[2] = NULL;
    pid_t *pids = calloc(cmd_count, sizeof(*pids));
    if (!pids){
        perror("msh");
        return -1;
    }

    // setting up all the pipelines
    if (num_pipelines > 0){
        pipes = calloc(num_pipelines, sizeof(*pipes));
        if (!pipes){
            perror("msh");
            free(pids);
            return -1;
        }

        for (size_t i = 0; i < num_pipelines; i++){
            pipes[i][0] = -1;
            pipes[i][1] = -1;
            if (pipe(pipes[i]) < 0){
                perror("msh");
                close_all_pipes(pipes, num_pipelines);
                free(pipes);
                free(pids);
                return -1;
            }
        }
    }

    size_t spawned = 0;

    for (size_t i = 0; i < cmd_count; i++){
        const Command *cmd = &pipeline->cmds[i];
        if (!cmd->argv || !cmd->argv[0]){
            fprintf(stderr, "msh: missing command name\n");
            close_all_pipes(pipes, num_pipelines);
            free(pipes);

            for (size_t j = 0; j < spawned; j++){
                int st = 0;
                pid_t w;
                do{
                    w = waitpid(pids[j], &st, 0);
                } while (w < 0 && errno == EINTR);
                
            }
            free(pids);
            return -1;
        }
        
        pid_t pid = fork();
        if (pid < 0){
            perror("msh");
            close_all_pipes(pipes, num_pipelines);
            free(pipes);

            for (size_t j = 0; j < spawned; j++){
                int st = 0;
                pid_t w;
                do{
                    w = waitpid(pids[j], &st, 0);
                } while (w < 0 && errno == EINTR);
                free(pids);
                return -1;
            }
        }

        if (pid == 0){
            signal(SIGINT, SIG_DFL);
            setup_child_io(cmd, i, cmd_count, pipes);
            free(pipes);
            free(pids);
            if (is_builtin(cmd->argv[0])){
                int exit_status = execute_builtin(cmd);
                fflush(stdout);
                _exit(exit_status);
            }
            execvp(cmd->argv[0], cmd->argv);
            perror(cmd->argv[0]);
            _exit(127);
        }

        pids[spawned++] = pid;


    }

    close_all_pipes(pipes, num_pipelines);
    free(pipes);

    if (pipeline->background){
        printf("[");
        for (size_t i = 0; i < spawned; i++){
            printf("%d", pids[i]);
            if (i + 1 < spawned){
                printf(", ");
            }
        }
        printf("]\n");
        free(pids);
        return 0;
    }

    int exit_status = 0;
    for (size_t i = 0; i < spawned; i++){
        int status = 0;
        pid_t w;
        do {
            w = waitpid(pids[i], &status, 0);
        } while (w < 0 && errno == EINTR);

        if (w >= 0 && i == cmd_count - 1){
            if (WIFEXITED(status)){
                exit_status = WEXITSTATUS(status);
            } else if (WIFSIGNALED(status)){
                exit_status = WTERMSIG(status) + 128;
            }
        }
    }

    free(pids);
    return exit_status;


}
