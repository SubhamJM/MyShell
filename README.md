# To Compile the project:

gcc -Iinclude src/*.c -o build/mysh

mkdir -p build && gcc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g -fsanitize=address,undefined -Iinclude src/main.c src/shell.c src/lexer.c -o build/mysh

