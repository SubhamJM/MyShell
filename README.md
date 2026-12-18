# MyShell (`mysh`)

MyShell is a custom Unix shell built from scratch in C for Linux. It is a hobby project exploring how shells interpret commands, manage processes, and connect programs using POSIX APIs.

The implementation follows a modular lexer, parser, and executor architecture.

## Features

- External command execution using `fork()` and `execvp()`.
- Built-in commands for managing the working directory and environment.
- Multi-stage pipelines using `pipe()` and `dup2()`.
- Input, output, and append redirection (`<`, `>`, `>>`) for external commands and pipeline stages.
- Single and double quoting, empty quoted arguments, and basic escaping within double quotes.
- Foreground process management and child process reaping using `waitpid()`.
- Syntax error handling for malformed pipelines, redirections, and unclosed quotes.
- Lexer and parser unit tests with sanitizer-enabled builds.

## Getting started

### Requirements

- Linux
- GCC with C11 support
- GNU Make

### Build and run

From the project root, run

```sh
make
./build/mysh
```

Alternatively, use `make run` to build and launch the shell.

## Example usage

```text
msh> echo "Hello from MyShell"
Hello from MyShell
msh> echo hello | tr a-z A-Z
HELLO
msh> echo hello > example.txt
msh> echo world >> example.txt
msh> cat < example.txt | wc -l
2
msh> export MY_VAR=hello
msh> printenv MY_VAR
hello
msh> unset MY_VAR
msh> cd /tmp
msh> pwd
/tmp
msh> exit
```

## Built-in commands

| Command | Description |
| --- | --- |
| `cd [directory]` | Change the working directory. Defaults to `$HOME`. |
| `pwd` | Print the current working directory. |
| `export NAME=value` | Set an environment variable inherited by child processes. |
| `unset NAME` | Remove an environment variable. |
| `help` | Display built-in command usage. |
| `exit [code]` | Exit the shell with an optional status code. |

Standalone built-ins execute in the shell process itself, allowing changes to its working directory and environment to persist. Built-ins within pipelines execute in child processes.

## Architecture

```mermaid
flowchart TD
    A[User input] --> B[Lexer]
    B --> C[Token array]
    C --> D[Parser]
    D --> E[Pipeline and commands]
    E --> F[Executor]
    F --> G[Standalone built-in]
    F --> H[Child processes]
    H --> I[Pipe and redirection setup]
    I --> J[Built-in or external command]
    J --> K[Wait for children]
    G --> L[Shell loop]
    K --> L
    L --> A
```

| Module | Responsibility |
| --- | --- |
| `shell.c` | Reads input and manages the interactive shell loop. |
| `lexer.c` | Converts input into tokens using a state-based lexer. |
| `parser.c` | Organizes tokens into commands, pipelines, and file redirections. |
| `executor.c` | Creates child processes, configures file descriptors, and executes pipelines. |
| `builtin.c` | Implements commands that are handled internally by the shell. |

## Project structure

```text
MyShell/
├── include/          # Module headers
├── src/              # Shell implementation
│   ├── main.c
│   ├── shell.c
│   ├── lexer.c
│   ├── parser.c
│   ├── executor.c
│   └── builtin.c
├── tests/
│   ├── test_lexer.c
│   └── test_parser.c
├── Makefile
└── README.md
```

## Testing

```sh
make test
```

The unit tests cover tokenization, quoting, pipelines, redirections, and common syntax errors. The build enables AddressSanitizer and UndefinedBehaviorSanitizer to help detect memory errors and undefined behavior.

Use `make clean` to remove build artifacts.

## Roadmap

- [x] External commands and built-ins
- [x] Multi-stage pipelines
- [x] File redirection for child processes
- [ ] Redirection for standalone built-ins
- [ ] Background process execution (`&`)
- [ ] Background child process reaping
- [ ] Signal handling
- [ ] Job control (`jobs`, `fg`, `bg`)
- [ ] Command history and tab completion
- [ ] Environment variable expansion
- [ ] Customizable prompt

## Technologies

C (C11), Linux, POSIX APIs, GCC, GNU Make, AddressSanitizer, and UndefinedBehaviorSanitizer.
