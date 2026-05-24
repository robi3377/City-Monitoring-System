/*
 * monitor_reports.c — Phase 3 version
 *
 * Changes from Phase 2:
 *  - Accepts an optional pipe write-fd as argv[1] (used when launched by hub_mon)
 *  - At startup, checks .monitor_pid; if another monitor is already running,
 *    sends an error message through the pipe and exits immediately
 *  - All output lines are prefixed with a type tag so hub_mon can parse them:
 *      MSG|<text>     — informational message
 *      NEW_REPORT|<text> — SIGUSR1 notification
 *      ERROR|<text>   — error (e.g. duplicate monitor)
 *      SHUTDOWN|<text>— monitor is about to exit
 *  - When no pipe fd is given (standalone / Phase 2 mode), output goes to stdout
 *    in the old plain format for backwards compatibility
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

#define PID_FILE ".monitor_pid"

/* Global write-end fd for hub pipe; -1 = standalone mode */
static int g_pipe_fd = -1;

static volatile sig_atomic_t g_shutdown  = 0;
static volatile sig_atomic_t g_new_report = 0;

/* ------------------------------------------------------------------ */
/*  Structured output helpers                                           */
/* ------------------------------------------------------------------ */

/* Write a tagged line to the pipe (hub mode) or plain to stdout (standalone). */
static void emit(const char *tag, const char *text) {
    char buf[512];
    if (g_pipe_fd >= 0) {
        int len = snprintf(buf, sizeof(buf), "%s|%s\n", tag, text);
        write(g_pipe_fd, buf, (size_t)len);
    } else {
        printf("[monitor] %s\n", text);
        fflush(stdout);
    }
}

/* ------------------------------------------------------------------ */
/*  Signal handlers — only async-signal-safe ops                       */
/* ------------------------------------------------------------------ */

static void handle_sigusr1(int signo) {
    (void)signo;
    g_new_report = 1;
}

static void handle_sigint(int signo) {
    (void)signo;
    g_shutdown = 1;
}

/* ------------------------------------------------------------------ */
/*  PID file helpers                                                    */
/* ------------------------------------------------------------------ */

/* Returns the PID stored in .monitor_pid, or -1 if not found / invalid. */
static pid_t read_existing_pid(void) {
    int fd = open(PID_FILE, O_RDONLY);
    if (fd < 0) return -1;
    char buf[32];
    memset(buf, 0, sizeof(buf));
    read(fd, buf, sizeof(buf) - 1);
    close(fd);
    pid_t p = (pid_t)atoi(buf);
    return (p > 0) ? p : -1;
}

static int write_pid_file(void) {
    int fd = open(PID_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) { perror("open .monitor_pid"); return -1; }
    char buf[32];
    int len = snprintf(buf, sizeof(buf), "%d\n", (int)getpid());
    if (write(fd, buf, (size_t)len) != len) {
        perror("write .monitor_pid"); close(fd); return -1;
    }
    close(fd);
    return 0;
}

static void remove_pid_file(void) {
    unlink(PID_FILE);
}

/* ------------------------------------------------------------------ */
/*  main                                                                */
/* ------------------------------------------------------------------ */

int main(int argc, char *argv[]) {
    /* Optional: pipe write-fd passed by hub_mon as argv[1] */
    if (argc >= 2) {
        g_pipe_fd = atoi(argv[1]);
        if (g_pipe_fd < 0) g_pipe_fd = -1;
    }

    /* Check if another monitor is already running */
    pid_t existing = read_existing_pid();
    if (existing > 0) {
        /* Try kill(pid, 0) to check if that process is alive */
        if (kill(existing, 0) == 0) {
            char msg[128];
            snprintf(msg, sizeof(msg),
                     "Another monitor is already running (PID %d). Exiting.",
                     (int)existing);
            emit("ERROR", msg);
            if (g_pipe_fd >= 0) close(g_pipe_fd);
            return 1;
        }
        /* Process is dead — stale PID file, proceed */
    }

    if (write_pid_file() != 0) {
        emit("ERROR", "Failed to write PID file.");
        if (g_pipe_fd >= 0) close(g_pipe_fd);
        return 1;
    }

    char start_msg[64];
    snprintf(start_msg, sizeof(start_msg),
             "Started. PID=%d. Waiting for signals.", (int)getpid());
    emit("MSG", start_msg);

    /* Register signal handlers with sigaction — never signal() */
    struct sigaction sa_usr1, sa_int;
    memset(&sa_usr1, 0, sizeof(sa_usr1));
    memset(&sa_int,  0, sizeof(sa_int));

    sa_usr1.sa_handler = handle_sigusr1;
    sigemptyset(&sa_usr1.sa_mask);
    sa_usr1.sa_flags = SA_RESTART;
    if (sigaction(SIGUSR1, &sa_usr1, NULL) != 0) {
        emit("ERROR", "sigaction SIGUSR1 failed.");
        remove_pid_file();
        if (g_pipe_fd >= 0) close(g_pipe_fd);
        return 1;
    }

    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;   /* no SA_RESTART: lets pause() return */
    if (sigaction(SIGINT, &sa_int, NULL) != 0) {
        emit("ERROR", "sigaction SIGINT failed.");
        remove_pid_file();
        if (g_pipe_fd >= 0) close(g_pipe_fd);
        return 1;
    }

    /* Main event loop */
    while (!g_shutdown) {
        pause();  /* sleep until any signal */

        if (g_new_report) {
            g_new_report = 0;
            emit("NEW_REPORT", "A new report has been added.");
        }
    }

    emit("SHUTDOWN", "SIGINT received. Shutting down.");
    remove_pid_file();
    emit("SHUTDOWN", "PID file removed. Goodbye.");

    if (g_pipe_fd >= 0) close(g_pipe_fd);
    return 0;
}
