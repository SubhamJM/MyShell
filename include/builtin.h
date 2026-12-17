#ifndef MSH_BUILTIN
#define MSH_BUILTIN

#include "parser.h"

bool is_builtin(const char *cmd);
int execute_builtin(const Command *cmd);


#endif 
