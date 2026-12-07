#include "lexer.h"
#include "parser.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static bool parse_line_ok(const char *line, Pipeline *out_pipe) {
    size_t tok_count = 0;
    Token *tokens = lex(line, &tok_count);
    assert(tokens != NULL);

    bool ok = parse_tokens(tokens, tok_count, out_pipe);
    free_tokens(tokens, tok_count);
    return ok;
}

static void assert_parse_fails(const char *line) {
    Pipeline pipe = { .cmds = NULL, .count = 99 };
    bool ok = parse_line_ok(line, &pipe);
    assert(!ok);
    assert(pipe.cmds == NULL);
    assert(pipe.count == 0);
    free_pipeline(&pipe);
}

static void test_single_command_and_redirections(void) {
    Pipeline pipe = {0};
    assert(parse_line_ok("cat < in.txt -n >> out.txt", &pipe));
    assert(pipe.count == 1);

    const Command *cmd = &pipe.cmds[0];
    assert(cmd->argc == 2);
    assert(strcmp(cmd->argv[0], "cat") == 0);
    assert(strcmp(cmd->argv[1], "-n") == 0);
    assert(cmd->argv[2] == NULL);

    assert(cmd->infile != NULL && strcmp(cmd->infile, "in.txt") == 0);
    assert(cmd->outfile != NULL && strcmp(cmd->outfile, "out.txt") == 0);
    assert(cmd->append == true);

    free_pipeline(&pipe);
}

static void test_pipeline_and_overwrite_redir(void) {
    Pipeline pipe = {0};
    assert(parse_line_ok("cat file.txt | grep \"err\" > filtered.txt | wc -l", &pipe));
    assert(pipe.count == 3);

    // Stage 0: cat file.txt
    assert(pipe.cmds[0].argc == 2);
    assert(strcmp(pipe.cmds[0].argv[0], "cat") == 0);
    assert(strcmp(pipe.cmds[0].argv[1], "file.txt") == 0);
    assert(pipe.cmds[0].argv[2] == NULL);
    assert(pipe.cmds[0].infile == NULL);
    assert(pipe.cmds[0].outfile == NULL);

    // Stage 1: grep err > filtered.txt
    assert(pipe.cmds[1].argc == 2);
    assert(strcmp(pipe.cmds[1].argv[0], "grep") == 0);
    assert(strcmp(pipe.cmds[1].argv[1], "err") == 0);
    assert(pipe.cmds[1].argv[2] == NULL);
    assert(pipe.cmds[1].outfile != NULL && strcmp(pipe.cmds[1].outfile, "filtered.txt") == 0);
    assert(pipe.cmds[1].append == false);

    // Stage 2: wc -l
    assert(pipe.cmds[2].argc == 2);
    assert(strcmp(pipe.cmds[2].argv[0], "wc") == 0);
    assert(strcmp(pipe.cmds[2].argv[1], "-l") == 0);
    assert(pipe.cmds[2].argv[2] == NULL);

    free_pipeline(&pipe);
}

static void test_syntax_errors(void) {
    assert_parse_fails("| ls");
    assert_parse_fails("ls |");
    assert_parse_fails("ls | | wc");
    assert_parse_fails("cat <");
    assert_parse_fails("echo hi >");
    assert_parse_fails("echo hi >>");
    assert_parse_fails("> | ls");
}

int main(void) {
    test_single_command_and_redirections();
    test_pipeline_and_overwrite_redir();
    test_syntax_errors();
    printf("All parser tests passed!\n");
    return 0;
}
