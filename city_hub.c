/*
 * city_hub.c — Phase 3
 *
 * Interactive command-line hub. Commands:
 *   start_monitor
 *       Spawns hub_mon (an intermediate child process) which in turn forks
 *       the monitor_reports executable. hub_mon sets up a pipe so it can read
 *       monitor output and relay it to the user.
 *
 *   calculate_scores <district1> [district2 ...]
 *       For each district, spawns a scorer child with a pipe redirected via
 *       dup2() so scorer's stdout flows into the pipe. Collects all output and
 *       prints a combined workload report.
 *
 *   stop_monitor
 *       Sends SIGINT to the running monitor (reads PID from .monitor_pid).
 *
 *   quit / exit
 *       Exit city_hub.
 *
 * System calls used: pipe(), fork(), execvp(), dup2(), read(), write(),
 *                    waitpid(), kill(), open(), close()
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>

#define PID_FILE      ".monitor_pid"
#define MAX_LINE      512
#define MAX_DISTRICTS 16

/* ------------------------------------------------------------------ */
/*  Helpers                                                             */
/* ------------------------------------------------------------------ */

/* Read monitor PID from .monitor_pid; returns -1 if not found. */
static pid_t read_monitor_pid(void) {
    int fd = open(PID_FILE, O_RDONLY);
    if (fd < 0) return -1;
    char buf[32];
    memset(buf, 0, sizeof(buf));
    read(fd, buf, sizeof(buf) - 1);
    close(fd);
    pid_t p = (pid_t)atoi(buf);
    return (p > 0) ? p : -1;
}

/* ------------------------------------------------------------------ */
/*  hub_mon: intermediate child that runs monitor_reports via a pipe   */
/* ------------------------------------------------------------------ */

/*
 * This function is called in the hub_mon child process.
 * It creates a pipe, forks monitor_reports as a grandchild,
 * and reads/relays structured messages back to city_hub's stdout.
 */
static void run_hub_mon(void) {
    int pipefd[2];
    if (pipe(pipefd) != 0) {
        perror("hub_mon: pipe");
        _exit(1);
    }

    pid_t mon_pid = fork();
    if (mon_pid < 0) {
        perror("hub_mon: fork monitor");
        _exit(1);
    }

    if (mon_pid == 0) {
        /* Grandchild: monitor_reports
         * Close the read end; write end is passed as argv[1] */
        close(pipefd[0]);
        char fd_str[16];
        snprintf(fd_str, sizeof(fd_str), "%d", pipefd[1]);
        char *args[] = { "./monitor_reports", fd_str, NULL };
        execvp("./monitor_reports", args);
        perror("execvp monitor_reports");
        _exit(1);
    }

    /* hub_mon: close write end, read from read end */
    close(pipefd[1]);

    char buf[MAX_LINE];
    ssize_t n;
    int monitor_ended = 0;

    while (!monitor_ended &&
           (n = read(pipefd[0], buf, sizeof(buf) - 1)) > 0) {
        buf[n] = '\0';

        /* Split on newlines — multiple lines may arrive in one read */
        char *line = buf;
        char *nl;
        while ((nl = strchr(line, '\n')) != NULL) {
            *nl = '\0';

            /* Parse the tag|message format */
            char *sep = strchr(line, '|');
            if (sep) {
                *sep = '\0';
                const char *tag = line;
                const char *msg = sep + 1;

                if (strcmp(tag, "MSG") == 0) {
                    printf("[hub] Monitor: %s\n", msg);
                } else if (strcmp(tag, "NEW_REPORT") == 0) {
                    printf("[hub] Monitor alert: %s\n", msg);
                } else if (strcmp(tag, "ERROR") == 0) {
                    printf("[hub] Monitor ERROR: %s\n", msg);
                    monitor_ended = 1;
                } else if (strcmp(tag, "SHUTDOWN") == 0) {
                    printf("[hub] Monitor shutdown: %s\n", msg);
                    monitor_ended = 1;
                } else {
                    printf("[hub] Monitor (unknown): %s\n", msg);
                }
            } else {
                /* Plain line (no tag) — print as-is */
                printf("[hub] Monitor: %s\n", line);
            }
            fflush(stdout);
            line = nl + 1;
        }
    }

    close(pipefd[0]);

    int status;
    waitpid(mon_pid, &status, 0);

    if (monitor_ended)
        printf("[hub] Monitor process has ended.\n");
    else
        printf("[hub] Monitor pipe closed unexpectedly.\n");
    fflush(stdout);

    _exit(0);
}

/* ------------------------------------------------------------------ */
/*  start_monitor command                                               */
/* ------------------------------------------------------------------ */

static pid_t g_hub_mon_pid = -1;

static void cmd_start_monitor(void) {
    /* Check if a monitor is already running */
    pid_t existing = read_monitor_pid();
    if (existing > 0 && kill(existing, 0) == 0) {
        printf("[hub] A monitor is already running (PID %d).\n", (int)existing);
        return;
    }

    pid_t pid = fork();
    if (pid < 0) { perror("fork hub_mon"); return; }

    if (pid == 0) {
        /* Child: become hub_mon */
        run_hub_mon();
        _exit(0);
    }

    g_hub_mon_pid = pid;
    printf("[hub] hub_mon started (PID %d). Monitor launching...\n", (int)pid);
    fflush(stdout);

    /* Small delay so monitor can write its PID file before next command */
    usleep(300000);
}

/* ------------------------------------------------------------------ */
/*  stop_monitor command                                                */
/* ------------------------------------------------------------------ */

static void cmd_stop_monitor(void) {
    pid_t mon_pid = read_monitor_pid();
    if (mon_pid < 0) {
        printf("[hub] No monitor PID file found. Is the monitor running?\n");
        return;
    }
    if (kill(mon_pid, SIGINT) != 0) {
        printf("[hub] Failed to send SIGINT to monitor (PID %d): %s\n",
               (int)mon_pid, strerror(errno));
        return;
    }
    printf("[hub] Sent SIGINT to monitor (PID %d).\n", (int)mon_pid);

    /* Wait briefly for hub_mon to finish too */
    if (g_hub_mon_pid > 0) {
        usleep(500000);
        waitpid(g_hub_mon_pid, NULL, WNOHANG);
        g_hub_mon_pid = -1;
    }
}

/* ------------------------------------------------------------------ */
/*  calculate_scores command                                            */
/* ------------------------------------------------------------------ */

static void cmd_calculate_scores(char *districts[], int num_districts) {
    if (num_districts == 0) {
        printf("[hub] Usage: calculate_scores <district1> [district2 ...]\n");
        return;
    }

    printf("[hub] === Workload Score Report ===\n");

    for (int i = 0; i < num_districts; i++) {
        const char *district = districts[i];

        /* Create pipe for this scorer */
        int pipefd[2];
        if (pipe(pipefd) != 0) {
            perror("pipe");
            continue;
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork scorer");
            close(pipefd[0]);
            close(pipefd[1]);
            continue;
        }

        if (pid == 0) {
            /* Child: redirect stdout to pipe write end via dup2() */
            close(pipefd[0]);
            if (dup2(pipefd[1], STDOUT_FILENO) < 0) {
                perror("dup2");
                _exit(1);
            }
            close(pipefd[1]);
            char *args[] = { "./scorer", (char *)district, NULL };
            execvp("./scorer", args);
            perror("execvp scorer");
            _exit(1);
        }

        /* Parent: close write end, read scorer output */
        close(pipefd[1]);

        char buf[MAX_LINE * 4];
        ssize_t total = 0, n;
        while ((n = read(pipefd[0], buf + total,
                         sizeof(buf) - 1 - (size_t)total)) > 0) {
            total += n;
        }
        buf[total] = '\0';
        close(pipefd[0]);

        int status;
        waitpid(pid, &status, 0);

        /* Parse and display scorer output */
        char *line = buf;
        char *nl;
        int printed = 0;
        while ((nl = strchr(line, '\n')) != NULL) {
            *nl = '\0';
            if (strlen(line) == 0) { line = nl + 1; continue; }

            /* Format: SCORER_RESULT|district|inspector|score=N|reports=N
             *      or SCORER_RESULT|district|NO_REPORTS
             *      or SCORER_ERROR|district|message             */
            char *tok[6];
            int   ntok = 0;
            char  tmp[MAX_LINE];
            strncpy(tmp, line, sizeof(tmp) - 1);
            char *p = strtok(tmp, "|");
            while (p && ntok < 6) { tok[ntok++] = p; p = strtok(NULL, "|"); }

            if (ntok >= 1 && strcmp(tok[0], "SCORER_RESULT") == 0) {
                if (ntok >= 3 && strcmp(tok[2], "NO_REPORTS") == 0) {
                    printf("[hub]   District %-12s : (no reports)\n", district);
                } else if (ntok >= 5) {
                    /* score=N -> extract number */
                    int score = 0, reports = 0;
                    sscanf(tok[3], "score=%d",   &score);
                    sscanf(tok[4], "reports=%d", &reports);
                    printf("[hub]   District %-12s  Inspector %-16s  score=%d  (%d report%s)\n",
                           district, tok[2], score, reports, reports == 1 ? "" : "s");
                }
                printed = 1;
            } else if (ntok >= 1 && strcmp(tok[0], "SCORER_ERROR") == 0) {
                printf("[hub]   District %-12s : ERROR - %s\n",
                       district, ntok >= 3 ? tok[2] : "unknown error");
                printed = 1;
            }

            line = nl + 1;
        }

        if (!printed)
            printf("[hub]   District %-12s : (no output from scorer)\n", district);
    }

    printf("[hub] === End of Report ===\n");
    fflush(stdout);
}

/* ------------------------------------------------------------------ */
/*  main — interactive REPL                                             */
/* ------------------------------------------------------------------ */

int main(void) {
    printf("=== City Hub ===\n");
    printf("Commands: start_monitor | stop_monitor | "
           "calculate_scores <districts...> | quit\n\n");
    fflush(stdout);

    char line[MAX_LINE];

    while (1) {
        printf("hub> ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) break;

        /* Strip trailing newline */
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';
        if (strlen(line) == 0) continue;

        /* Tokenise */
        char *tokens[MAX_DISTRICTS + 2];
        int   ntok = 0;
        char  tmp[MAX_LINE];
        strncpy(tmp, line, sizeof(tmp) - 1);
        char *tok = strtok(tmp, " \t");
        while (tok && ntok < MAX_DISTRICTS + 1) {
            tokens[ntok++] = tok;
            tok = strtok(NULL, " \t");
        }
        if (ntok == 0) continue;

        const char *cmd = tokens[0];

        if (strcmp(cmd, "start_monitor") == 0) {
            cmd_start_monitor();

        } else if (strcmp(cmd, "stop_monitor") == 0) {
            cmd_stop_monitor();

        } else if (strcmp(cmd, "calculate_scores") == 0) {
            cmd_calculate_scores(&tokens[1], ntok - 1);

        } else if (strcmp(cmd, "quit") == 0 || strcmp(cmd, "exit") == 0) {
            /* Clean up: stop monitor if running */
            pid_t mon_pid = read_monitor_pid();
            if (mon_pid > 0 && kill(mon_pid, 0) == 0) {
                printf("[hub] Stopping monitor before exit...\n");
                cmd_stop_monitor();
            }
            printf("[hub] Goodbye.\n");
            break;

        } else {
            printf("[hub] Unknown command: '%s'\n", cmd);
            printf("[hub] Commands: start_monitor | stop_monitor | "
                   "calculate_scores <districts...> | quit\n");
        }
    }

    return 0;
}
