#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/stat.h>
#include "logging.h"

void log_action(const char *district_id, const char *role,
                const char *user, const char *action) {
    char path[256];
    snprintf(path, sizeof(path), "%s/logged_district", district_id);

    time_t now = time(NULL);
    char timebuf[64];
    struct tm *tm_info = localtime(&now);
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", tm_info);

    char line[512];
    snprintf(line, sizeof(line), "[%s] role=%s user=%s action=%s\n",
             timebuf, role, user, action);

    struct stat st;
    if (stat(path, &st) == 0 && (st.st_mode & S_IWUSR)) {
        int fd = open(path, O_WRONLY | O_APPEND);
        if (fd >= 0) {
            write(fd, line, strlen(line));
            close(fd);
        }
    }
}
