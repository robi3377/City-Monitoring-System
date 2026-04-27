#ifndef CLI_H
#define CLI_H

typedef struct {
    char role[32];      /* "inspector" or "manager"   */
    char user[64];      /* value of --user             */
    char command[32];   /* e.g. "add", "list", "view"  */
    char args[4][64];   /* positional args after command (district, id, ...) */
    int  arg_count;
} CLIArgs;

int parse_args(int argc, char *argv[], CLIArgs *out);

#endif
