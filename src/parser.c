#include "parser.h"
#include "lexer.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// function for freeing Command instance
static void free_command_fields(Command *cmd){
    if (!cmd) return;
    
    if (cmd->argv){
        for (size_t i = 0; i < cmd->argc; i++){
            free(cmd->argv[i]);
        }
        free(cmd->argv);
    }

    free(cmd->infile);
    free(cmd->outfile);

    cmd->argv = NULL;
    cmd->argc = 0;
    cmd->infile = NULL;
    cmd->outfile = NULL;
    cmd->append = false;
}


// function to free Pipeline fields
void free_pipeline(Pipeline *pipeline){
    if (!pipeline) return;
    if (pipeline->cmds){
        for (size_t i = 0; i < pipeline->count; i++){
            free_command_fields(&pipeline->cmds[i]);
        }
        free(pipeline->cmds);
    }

    pipeline->cmds = NULL;
    pipeline->count = 0;
    pipeline->background = false;

}

// function to add arguments to a single Command instance
static bool cmd_add_arg(Command *cmd, const char *word){
    char **grown = realloc(cmd->argv, (cmd->argc + 2)*(sizeof(*grown)));
    if (!grown) return false;
    cmd->argv = grown;

    char *copy = strdup(word);
    if (!copy) return false;

    (cmd->argv)[cmd->argc++] = copy;
    cmd->argv[cmd->argc] = NULL;

    return true;
}

//fuction to set redirections in cmd
static bool cmd_set_redir(Command *cmd, TokenType type, const char *target){
    char *copy = strdup(target);
    if (!copy) return false;

    if (type == TOK_REDIR_IN){
        free(cmd->infile);
        cmd->infile = copy;
    } else{
        free(cmd->outfile);
        cmd->outfile = copy;
        cmd->append = (type == TOK_REDIR_APPEND);
    }

    return true;
}


// function to push a command instance into the pipeline
static bool pipeline_push_cmd(Pipeline *pipeline, size_t *cap, Command cmd){
    if (pipeline->count == *cap){
        size_t next_cap = (*cap == 0) ? 4 : (*cap * 2);
        Command *grown = realloc(pipeline->cmds, next_cap*sizeof(*grown));
        if (!grown) return false;
        *cap = next_cap;
        pipeline->cmds = grown;
    }

    (pipeline->cmds)[pipeline->count++] = cmd;
    return true;
}

// repeated function of failing to parse
static bool fail_parse(Pipeline *pipe, Command *cmd, size_t *cap){
    *cap = 0;
    free_command_fields(cmd);
    free_pipeline(pipe);
    return false;
}



bool parse_tokens(const Token *tokens, size_t len_tokens, Pipeline *out_pipeline){
    if (!out_pipeline) return false;
    out_pipeline->cmds = NULL;
    out_pipeline->count = 0;
    out_pipeline->background = false;
    if (!tokens || len_tokens == 0) return false;

    Pipeline pipe = {.cmds = NULL, .count = 0};
    size_t pipecap = 0;
    Command curr = {.argc = 0};
    bool curr_has_item = false;
    bool saw_eof = false;

    for (size_t i = 0; i < len_tokens; i++){
        const Token *token = &tokens[i];
        
        switch (token->type){
            case TOK_WORD: {
                if (!token->value || !cmd_add_arg(&curr, token->value)){
                    perror("msh");
                    return fail_parse(&pipe, &curr, &pipecap);
                }
                curr_has_item = true;
                break;
            }

            case TOK_REDIR_IN:
            case TOK_REDIR_OUT:
            case TOK_REDIR_APPEND: {
                if (i + 1 >= len_tokens || tokens[i+1].type != TOK_WORD || !tokens[i+1].value){
                    fprintf(stderr, "msh: syntax error near unexpected token for redirection\n");
                    return fail_parse(&pipe, &curr, &pipecap);
                }
                i++;
                if (!cmd_set_redir(&curr, token->type, tokens[i].value)){
                    perror("msh");
                    return fail_parse(&pipe, &curr, &pipecap);
                }

                curr_has_item = true;
                break;
            }

            case TOK_BACKGROUND : {
                if (curr.argc > 0 && (i+1 == len_tokens || tokens[i+1].type == TOK_EOF)){
                    pipe.background = true;
                } else {
                    fprintf(stderr, "msh: syntax error near unexpected token '&'\n");
                    return fail_parse(&pipe, &curr, &pipecap);
                }
                
                break;
            }


            case TOK_PIPE : {
                if (!curr_has_item){
                    fprintf(stderr, "msh: syntax error near unexpected token '|'\n");
                    return fail_parse(&pipe, &curr, &pipecap);
                }
                if (!pipeline_push_cmd(&pipe, &pipecap, curr)){
                    perror("msh");
                    return fail_parse(&pipe, &curr, &pipecap);
                }
                curr = (Command){.argc = 0};
                curr_has_item = false;
                break;
            }

            case TOK_EOF : {
                saw_eof = true;
                if (!curr_has_item){
                    fprintf(stderr, "msh: syntax error: unexpected end of file!\n");
                    return fail_parse(&pipe, &curr, &pipecap);
                }
                if (!pipeline_push_cmd(&pipe, &pipecap, curr)){
                    perror("msh");
                    return fail_parse(&pipe, &curr, &pipecap);
                }
                curr = (Command){.argc = 0};
                curr_has_item = false;
                break;
            }

        }

        if (saw_eof){
            break;
        }
    }

    if (!saw_eof){
        fprintf(stderr, "msh: syntax error: missing EOF token\n");
        return fail_parse(&pipe, &curr, &pipecap);
    }

    *out_pipeline = pipe;
    return true;
}

