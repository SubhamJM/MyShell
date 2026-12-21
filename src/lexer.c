#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"

//character pusher to the string buffer
bool buf_push(char **buf, size_t *len, size_t *cap, char ch){
    if (*len + 2 > *cap){
        size_t new_cap = (*cap == 0) ? 32 : *cap*2;
        char *grown = realloc(*buf, new_cap);
        if (!grown) return false;
        *buf = grown;
        *cap = new_cap;
    }
    (*buf)[(*len)++] = ch;
    (*buf)[*len] = '\0';

    return true;
}

//token pusher to the tokens array
bool token_push(Token **tokens, size_t *len, size_t *cap, Token t){
    if (*len == *cap){
        size_t next_cap = (*cap == 0) ? 4 : *cap*2;
        Token *grown = realloc(*tokens, next_cap*sizeof(**tokens));
        if (!grown) return false;

        *cap = next_cap;
        *tokens = grown;
    }
    (*tokens)[(*len)++] = t;

    return true;
}



// Helper function to flush the accumulated token into the Token array
bool flush_token(Token **tokens, size_t *lentokens, size_t *captokens, char **buf, size_t *len, size_t *cap, bool *inword, TokenType tokentype){
    char *word = *buf ? *buf : calloc(1, 1);
    if (!word){
        return false;
    }
    Token t = {tokentype, word};
    if (!token_push(tokens, lentokens, captokens, t)){
        free(word);
        return false;
    }
    *buf = NULL;
    *len = 0;
    *cap = 0;
    *inword = false;
    return true;
}


//freeing memory of tokens
void free_tokens(Token *tokens, size_t count){
    if (!tokens) return;
    for (size_t i = 0; i < count; i++){
        free(tokens[i].value);
    }
    free(tokens);
}

// helper function for getting env variable value
const char *get_env_value(const char *line, size_t *index){
    size_t start = *index;
    if (isdigit(line[start])){
        (*index)++;
        return NULL;
    }
    if (line[start] == '{'){
        start++;
        size_t var_start = start;
        while (line[start] != '}' && line[start] != '\0'){
            start++;
        }
        if (line[start] == '}'){
            size_t len = start - var_start;
            char *name = strndup(line + var_start, len);
            if (!name){
                return NULL;
            }
            const char *value = getenv(name);
            free(name);
            *index = start + 1; // Move index past the closing brace
            return value;
        } else {
            // No closing brace found, treat as normal variable
            *index = var_start - 1; // Reset index to before the opening brace
        }
    }
    while (isalnum(line[*index]) || line[*index] == '_'){
        (*index)++;
    }
    size_t len = *index - start;
    char *name = strndup(line + start, len);
    if (!name){
        return NULL;
    }
    const char *value = getenv(name);
    free(name);
    return value;
}



// Main Lexer function for the shell
Token *lex(const char *line, size_t *out_count){
    State       state = STATE_NORMAL;
    bool        inword = false;
    char        *buf = NULL;
    size_t      len = 0;
    size_t      cap = 0;
    Token       *tokens = NULL;
    size_t      lentokens = 0;
    size_t      captokens = 0;
    size_t      lenofline = strlen(line);



    for (size_t i = 0; i < lenofline; i++){
        char ch = line[i];

        if (ch == '\\' && i + 1 < lenofline){
            i++;
            inword = true;
            if (!buf_push(&buf, &len, &cap, line[i])){
                free(buf);
                free_tokens(tokens, lentokens);
                *out_count = 0;
                perror("msh");
                return NULL;
            }
            continue;
        } else if (ch == '$' && state != STATE_SINGLE_QUOTE){
            size_t var_start = i + 1;
            size_t var_index = var_start;
            const char *value = get_env_value(line, &var_index);
            if (value){
                for (size_t j = 0; value[j] != '\0'; j++){
                    if (!buf_push(&buf, &len, &cap, value[j])){
                        free(buf);
                        free_tokens(tokens, lentokens);
                        *out_count = 0;
                        perror("msh");
                        return NULL;
                    }
                }
                inword = true;
            }
            i = var_index - 1; // Adjust the main loop index
            continue;
        }


        if (state == STATE_SINGLE_QUOTE){
             if (ch == '\''){
                state = STATE_NORMAL;
            } else{
                inword = true;
                bool ispushed = buf_push(&buf, &len, &cap, ch);
                if (!ispushed){
                    free(buf);
                    free_tokens(tokens, lentokens);
                    *out_count = 0;
                    perror("msh");
                    return NULL;
                }
            }
        } else if (state == STATE_DOUBLE_QUOTE){
            if (ch == '\"'){
                state = STATE_NORMAL;
            } 
            else if (ch == '\\' && i + 1 < lenofline && (line[i+1] == '"' || line[i+1] == '\\')){
                i++;
                inword = true;
                if (!buf_push(&buf, &len, &cap, line[i])){
                    free(buf);
                    free_tokens(tokens, lentokens);
                    *out_count = 0;
                    perror("msh");
                    return NULL;
                }
            }

            else {
                inword = true;
                if (!buf_push(&buf, &len, &cap, ch)){
                    free(buf);
                    free_tokens(tokens, lentokens);
                    *out_count = 0;
                    perror("msh");
                    return NULL;
                }
            }
        } else { //NORMAL_STATE
            
            if (ch == '\''){
                state = STATE_SINGLE_QUOTE;
                inword = true;
            } else if (ch == '"'){
                state = STATE_DOUBLE_QUOTE;
                inword = true;
            } else if (ch == ' ' || ch == '\t'){
                if (inword){
                    if (!flush_token(&tokens, &lentokens, &captokens, &buf, &len, &cap, &inword, TOK_WORD)){
                        free(buf);
                        free_tokens(tokens, lentokens);
                        *out_count = 0;
                        perror("msh");
                        return NULL;

                    }
                    
                    inword = false;
                }
            } else if (ch == '|' || ch == '>' || ch == '<' || ch == '&'){
                if (inword){
                    if (!flush_token(&tokens, &lentokens, &captokens, &buf, &len, &cap, &inword, TOK_WORD)){
                        free(buf);
                        free_tokens(tokens, lentokens);
                        *out_count = 0;
                        perror("msh");
                        return NULL;

                    }
                    
                    inword = false;
                }
                if (ch == '&'){
                    Token t = {TOK_BACKGROUND, NULL};
                    if (!token_push(&tokens, &lentokens, &captokens, t)){
                        free(buf);
                        free_tokens(tokens, lentokens);
                        *out_count = 0;
                        perror("msh");
                        return NULL;
                    }
                }

                if (ch == '>' && i + 1 < lenofline && line[i+1] == '>'){
                    i++;
                    Token t = {TOK_REDIR_APPEND, NULL};
                    if (!token_push(&tokens, &lentokens, &captokens, t)){
                        free(buf);
                        free_tokens(tokens, lentokens);
                        *out_count = 0;
                        perror("msh");
                        return NULL;
                    }
                    
                } else{
                    if (ch == '>'){
                        Token t = {TOK_REDIR_OUT, NULL};
                        if (!token_push(&tokens, &lentokens, &captokens, t)){
                            free(buf);
                            free_tokens(tokens, lentokens);
                            *out_count = 0;
                            perror("msh");
                            return NULL;
                        }   
                    } else if (ch == '<'){
                        Token t = {TOK_REDIR_IN, NULL};
                        if (!token_push(&tokens, &lentokens, &captokens, t)){
                            free(buf);
                            free_tokens(tokens, lentokens);
                            *out_count = 0;
                            perror("msh");
                            return NULL;
                        }
                    } else if (ch == '|'){
                        Token t = {TOK_PIPE, NULL};
                        if (!token_push(&tokens, &lentokens, &captokens, t)){
                            free(buf);
                            free_tokens(tokens, lentokens);
                            *out_count = 0;
                            perror("msh");
                            return NULL;
                        }
                    }
                    
                }

            } else {
                inword = true;
                if (!buf_push(&buf, &len, &cap, ch)){
                    free(buf);
                    free_tokens(tokens, lentokens);
                    *out_count = 0;
                    perror("msh");
                    return NULL;        
                }
            }
        }
    }


    
    if (state != STATE_NORMAL) {
        fprintf(stderr, "msh: syntax error: unclosed quote\n");
        free(buf);
        free_tokens(tokens, lentokens);
        *out_count = 0;
        return NULL;
    }

    if (inword){
        if (!flush_token(&tokens, &lentokens, &captokens, &buf, &len, &cap, &inword, TOK_WORD)){
            free(buf);
            free_tokens(tokens, lentokens);
            *out_count = 0;
            inword = false;
            perror("msh");
            return NULL;
        }
    }
    Token t = {TOK_EOF, NULL};
    if (!token_push(&tokens, &lentokens, &captokens, t)){
        free(buf);
        free_tokens(tokens, lentokens);
        *out_count = 0;
        perror("msh");
        return NULL;
    }
    *out_count = lentokens;

    return tokens;
}




