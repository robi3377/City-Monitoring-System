#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/stat.h>

#define PID_FILE ".monitor_pid"

/* ------------------------------------------------------------------ */
/*  Async-signal-safe shutdown flag                                     */
/* ------------------------------------------------------------------ */
static volatile sig_atomic_t g_shutdown = 0;

/* ------------------------------------------------------------------ */
/*  Signal handlers                                                     */
/* ------------------------------------------------------------------ */

/*
 * SIGUSR1: a new report was added by city_manager.
 * write() is async-signal-safe; printf() is not.
 */
static void handle_sigusr1(int signo) {
    (void)signo;
    const char *msg = "[monitor] SIGUSR1 received: a new report has been added.\n";
    write(STDOUT_FILENO, msg, strlen(msg));
}

/*
 * SIGINT: shutdown. Set flag; main loop exits cleanly.
 */
static void handle_sigint(int signo) {
    (void)signo;
    g_shutdown = 1;
}

/* ------------------------------------------------------------------ */
/*  PID file helpers                                                    */
/* ------------------------------------------------------------------ */

static int write_pid_file(void) {
    int fd = open(PID_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        perror("open .monitor_pid");
        return -1;
    }
    char buf[32];
    int len = snprintf(buf, sizeof(buf), "%d\n", (int)getpid());
    if (write(fd, buf, (size_t)len) != len) {
        perror("write .monitor_pid");
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

static void remove_pid_file(void) {
    if (unlink(PID_FILE) != 0)
        perror("unlink .monitor_pid");
}

/* ------------------------------------------------------------------ */
/*  main                                                                */
/* ------------------------------------------------------------------ */

int main(void) {
    /* 1. Write PID to .monitor_pid (create or overwrite) */
    if (write_pid_file() != 0)
        return 1;

    printf("[monitor] Started. PID=%d written to %s\n",
           (int)getpid(), PID_FILE);
    printf("[monitor] Waiting for signals. "
           "Send SIGUSR1 to notify new report, SIGINT to stop.\n");
    fflush(stdout);

    /* 2. Register handlers with sigaction — never signal() */
    struct sigaction sa_usr1, sa_int;
    memset(&sa_usr1, 0, sizeof(sa_usr1));
    memset(&sa_int,  0, sizeof(sa_int));

    sa_usr1.sa_handler = handle_sigusr1;
    sigemptyset(&sa_usr1.sa_mask);
    sa_usr1.sa_flags = SA_RESTART;  /* restart interrupted syscalls for SIGUSR1 */
    if (sigaction(SIGUSR1, &sa_usr1, NULL) != 0) {
        perror("sigaction SIGUSR1");
        remove_pid_file();
        return 1;
    }

    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;            /* no SA_RESTART: lets pause() return on SIGINT */
    if (sigaction(SIGINT, &sa_int, NULL) != 0) {
        perror("sigaction SIGINT");
        remove_pid_file();
        return 1;
    }

    /* 3. Main loop — pause() sleeps until any signal is delivered */
    while (!g_shutdown) {
        pause();
    }

    /* 4. SIGINT received — clean up and exit */
    printf("\n[monitor] SIGINT received. Shutting down.\n");
    remove_pid_file();
    printf("[monitor] .monitor_pid removed. Goodbye.\n");
    return 0;
}
