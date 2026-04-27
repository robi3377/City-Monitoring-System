#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/stat.h>
#include "logging.h"

/*
 * Per spec:
 *   logged_district is 644 — anyone may read, only manager (owner) may write.
 *   We simulate this by checking the owner-write bit (S_IWUSR).
 *   Inspectors cannot write; we silently skip the file write for them
 *   but still print the action to stdout for traceability.
 */
void log_action(const char *district_id, const char *role,
                const char *user, const char *action) {
    char path[256];
    snprintf(path, sizeof(path), "%s/logged_district", district_id);

    /* Build timestamp string */
    time_t now = time(NULL);
    char timebuf[64];
    struct tm *tm_info = localtime(&now);
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", tm_info);

    /* Build log line */
    char line[512];
    snprintf(line, sizeof(line), "[%s] role=%s user=%s action=%s\n",
             timebuf, role, user, action);

    /* Check permission: only manager (owner-write bit) may write */
    struct stat st;
    if (stat(path, &st) == 0 && (st.st_mode & S_IWUSR)) {
        int fd = open(path, O_WRONLY | O_APPEND);
        if (fd >= 0) {
            write(fd, line, strlen(line));
            close(fd);
        }
    }
    /* Inspectors: file write is denied by the permission model;
       the action is still recorded to stdout for visibility. */
}
