#include "lexer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const char *token_type_name(TokenType type) {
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

static void print_tokens(const char *input, const Token *tokens, size_t count) {
    printf("Input: [%s] -> %zu tokens\n", input, count);
    for (size_t i = 0; i < count; i++) {
        printf("  [%zu] %-12s", i, token_type_name(tokens[i].type));
        if (tokens[i].value) {
            printf(" value=\"%s\"", tokens[i].value);
        }
        printf("\n");
    }
}

static void test_basic_and_operators(void) {
    size_t count = 0;
    const char *input = "cat file.txt|grep foo>>out.txt < in.txt";
    Token *toks = lex(input, &count);

    assert(toks != NULL);
    assert(count == 10);
    print_tokens(input, toks, count);

    assert(toks[0].type == TOK_WORD && strcmp(toks[0].value, "cat") == 0);
    assert(toks[1].type == TOK_WORD && strcmp(toks[1].value, "file.txt") == 0);
    assert(toks[2].type == TOK_PIPE && toks[2].value == NULL);
    assert(toks[3].type == TOK_WORD && strcmp(toks[3].value, "grep") == 0);
    assert(toks[4].type == TOK_WORD && strcmp(toks[4].value, "foo") == 0);
    assert(toks[5].type == TOK_REDIR_APPEND && toks[5].value == NULL);
    assert(toks[6].type == TOK_WORD && strcmp(toks[6].value, "out.txt") == 0);
    assert(toks[7].type == TOK_REDIR_IN && toks[7].value == NULL);
    assert(toks[8].type == TOK_WORD && strcmp(toks[8].value, "in.txt") == 0);
    assert(toks[9].type == TOK_EOF);
    // Note: adjust count to 10 and check toks[9].type == TOK_EOF

    free_tokens(toks, count);
}

static void test_quotes_and_gluing(void) {
    size_t count = 0;
    const char *input = "echo \"hello | world\" 'foo'\"bar\" \"\" \"a\\\"b\"";
    Token *toks = lex(input, &count);

    assert(toks != NULL);
    assert(count == 6);
    print_tokens(input, toks, count);

    assert(toks[0].type == TOK_WORD && strcmp(toks[0].value, "echo") == 0);
    assert(toks[1].type == TOK_WORD && strcmp(toks[1].value, "hello | world") == 0);
    assert(toks[2].type == TOK_WORD && strcmp(toks[2].value, "foobar") == 0);
    assert(toks[3].type == TOK_WORD && strcmp(toks[3].value, "") == 0);
    assert(toks[4].type == TOK_WORD && strcmp(toks[4].value, "a\"b") == 0);
    assert(toks[5].type == TOK_EOF);

    free_tokens(toks, count);
}

static void test_empty_and_unclosed_quote(void) {
    size_t count = 99;

    // 1. Whitespace-only input should produce just [TOK_EOF]
    Token *empty_toks = lex("   \t  ", &count);
    assert(empty_toks != NULL);
    assert(count == 1);
    assert(empty_toks[0].type == TOK_EOF);
    free_tokens(empty_toks, count);

    // 2. Unclosed quote should fail cleanly with NULL and count == 0
    Token *bad_toks = lex("echo \"unclosed", &count);
    assert(bad_toks == NULL);
    assert(count == 0);
}

int main(void) {
    test_basic_and_operators();
    test_quotes_and_gluing();
    test_empty_and_unclosed_quote();
    printf("\nAll lexer tests passed!\n");
    return 0;
}
