#ifndef CLI_H
#define CLI_H

typedef struct {
    char role[32];
    char user[64];
    char command[32];
    char args[8][64];
    int  arg_count;
} CLIArgs;

int parse_args(int argc, char *argv[], CLIArgs *out);

#endif
