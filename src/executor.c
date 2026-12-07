#include "executor.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>


static void close_all_pipes(int (*pipes)[2], size_t num_pipelines){
    if (!pipes){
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



int execute_pipeline(const Pipeline *pipeline){
    if (!pipeline || pipeline->count == 0) return 0;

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

}
