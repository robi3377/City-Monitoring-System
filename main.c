#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cli.h"
#include "district.h"
#include "operations.h"
#include "filter.h"
#include "symlinks.h"

int main(int argc, char *argv[]) {
    CLIArgs cli;
    if (parse_args(argc, argv, &cli) != 0)
        return 1;

    /* Validate role */
    if (strcmp(cli.role, "manager") != 0 && strcmp(cli.role, "inspector") != 0) {
        fprintf(stderr, "ERROR: Unknown role '%s'. Use 'manager' or 'inspector'.\n",
                cli.role);
        return 1;
    }

    /* ---------------------------------------------------------------- */
    /*  Command routing                                                   */
    /* ---------------------------------------------------------------- */

    /* --add <district_id> */
    if (strcmp(cli.command, "add") == 0) {
        if (cli.arg_count < 1) {
            fprintf(stderr, "Usage: --add <district_id>\n");
            return 1;
        }
        return (op_add(cli.args[0], cli.role, cli.user) < 0) ? 1 : 0;
    }

    /* --list <district_id> */
    if (strcmp(cli.command, "list") == 0) {
        if (cli.arg_count < 1) {
            fprintf(stderr, "Usage: --list <district_id>\n");
            return 1;
        }
        return (op_list(cli.args[0], cli.role) < 0) ? 1 : 0;
    }

    /* --view <district_id> <report_id> */
    if (strcmp(cli.command, "view") == 0) {
        if (cli.arg_count < 2) {
            fprintf(stderr, "Usage: --view <district_id> <report_id>\n");
            return 1;
        }
        return (op_view(cli.args[0], cli.role, atoi(cli.args[1])) < 0) ? 1 : 0;
    }

    /* --remove_report <district_id> <report_id> */
    if (strcmp(cli.command, "remove_report") == 0) {
        if (cli.arg_count < 2) {
            fprintf(stderr, "Usage: --remove_report <district_id> <report_id>\n");
            return 1;
        }
        return (op_remove_report(cli.args[0], cli.role, cli.user,
                                 atoi(cli.args[1])) < 0) ? 1 : 0;
    }

    /* --update_threshold <district_id> <value> */
    if (strcmp(cli.command, "update_threshold") == 0) {
        if (cli.arg_count < 2) {
            fprintf(stderr, "Usage: --update_threshold <district_id> <value>\n");
            return 1;
        }
        return (op_update_threshold(cli.args[0], cli.role, cli.user,
                                    atoi(cli.args[1])) < 0) ? 1 : 0;
    }

    /* --filter <district_id> <cond1> [cond2 ...] */
    if (strcmp(cli.command, "filter") == 0) {
        if (cli.arg_count < 2) {
            fprintf(stderr, "Usage: --filter <district_id> <condition> "
                    "[condition ...]\n"
                    "       condition format: field:op:value\n"
                    "       fields: severity category inspector timestamp\n"
                    "       ops:    == != < <= > >=\n");
            return 1;
        }
        /* args[0] = district_id, args[1..] = conditions */
        int num_cond = cli.arg_count - 1;
        return (op_filter(cli.args[0], cli.role,
                          &cli.args[1], num_cond) < 0) ? 1 : 0;
    }

    /* --links  (bonus: list all active symlinks) */
    if (strcmp(cli.command, "links") == 0) {
        printf("=== Active report symlinks ===\n");
        list_active_links();
        return 0;
    }

    fprintf(stderr, "ERROR: Unknown command '%s'.\n"
            "Valid commands: add, list, view, remove_report, "
            "update_threshold, filter, links\n", cli.command);
    return 1;
}
