#include <stdio.h>
#include <string.h>
#include "cli.h"

int parse_args(int argc, char *argv[], CLIArgs *out) {
    memset(out, 0, sizeof(*out));

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--role") == 0 && i + 1 < argc) {
            strncpy(out->role, argv[++i], sizeof(out->role) - 1);
        } else if (strcmp(argv[i], "--user") == 0 && i + 1 < argc) {
            strncpy(out->user, argv[++i], sizeof(out->user) - 1);
        } else if (strncmp(argv[i], "--", 2) == 0) {
            strncpy(out->command, argv[i] + 2, sizeof(out->command) - 1);
            out->arg_count = 0;
            while (i + 1 < argc && strncmp(argv[i + 1], "--", 2) != 0) {
                if (out->arg_count < 8)
                    strncpy(out->args[out->arg_count++], argv[++i],
                            sizeof(out->args[0]) - 1);
                else
                    i++;
            }
        }
    }

    if (out->role[0] == '\0' || out->command[0] == '\0') {
        fprintf(stderr, "Usage: city_manager --role <role> --user <user> "
                        "--<command> [args]\n");
        return -1;
    }
    return 0;
}
