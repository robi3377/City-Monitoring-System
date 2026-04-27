#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "permissions.h"

/*
 * Permission table (from project spec):
 *
 *  File              | manager (owner) | inspector (group)
 *  ------------------+-----------------+------------------
 *  district dir      | rwx             | r-x
 *  reports.dat       | rw-             | rw-
 *  district.cfg      | rw-             | r--
 *  logged_district   | rw-             | r--
 *
 * Manager  = owner  bits (S_IRUSR, S_IWUSR, S_IXUSR)
 * Inspector = group bits (S_IRGRP, S_IWGRP, S_IXGRP)
 */

int check_permission(const char *filepath, const char *role, int access_type) {
    struct stat st;

    if (stat(filepath, &st) != 0) {
        perror("stat");
        return -1;
    }

    mode_t mode = st.st_mode;
    int is_manager  = (strcmp(role, "manager")  == 0);
    int is_inspector = (strcmp(role, "inspector") == 0);

    if (!is_manager && !is_inspector) {
        fprintf(stderr, "ERROR: Unknown role '%s'.\n", role);
        return -1;
    }

    int has_access = 0;

    if (access_type == ACCESS_READ) {
        if (is_manager  && (mode & S_IRUSR)) has_access = 1;
        if (is_inspector && (mode & S_IRGRP)) has_access = 1;
    } else if (access_type == ACCESS_WRITE) {
        if (is_manager  && (mode & S_IWUSR)) has_access = 1;
        if (is_inspector && (mode & S_IWGRP)) has_access = 1;
    }

    if (!has_access) {
        fprintf(stderr, "ERROR: Role '%s' does not have %s access to '%s'.\n",
                role,
                (access_type == ACCESS_READ) ? "read" : "write",
                filepath);
        return -1;
    }

    return 0;
}
