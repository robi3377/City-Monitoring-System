#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include "symlinks.h"

/* ------------------------------------------------------------------ */
/*  create_active_link                                                  */
/* ------------------------------------------------------------------ */

int create_active_link(const char *district_id) {
    char link_name[256];
    char target[256];

    snprintf(link_name, sizeof(link_name), "active_reports-%s", district_id);
    snprintf(target,    sizeof(target),    "%s/reports.dat",     district_id);

    struct stat lst;

    /* Use lstat() — we want to inspect the link itself, not follow it */
    if (lstat(link_name, &lst) == 0) {
        if (S_ISLNK(lst.st_mode)) {
            /* Already exists — remove and recreate to keep it fresh */
            unlink(link_name);
        } else {
            fprintf(stderr, "WARNING: '%s' exists and is not a symlink. "
                    "Skipping link creation.\n", link_name);
            return -1;
        }
    }

    if (symlink(target, link_name) != 0) {
        perror("symlink");
        return -1;
    }

    printf("Symlink created: %s -> %s\n", link_name, target);
    return 0;
}

/* ------------------------------------------------------------------ */
/*  remove_active_link                                                  */
/* ------------------------------------------------------------------ */

int remove_active_link(const char *district_id) {
    char link_name[256];
    snprintf(link_name, sizeof(link_name), "active_reports-%s", district_id);

    struct stat lst;
    if (lstat(link_name, &lst) != 0) {
        /* Does not exist — nothing to do */
        return 0;
    }

    if (!S_ISLNK(lst.st_mode)) {
        fprintf(stderr, "WARNING: '%s' is not a symlink, not removing.\n",
                link_name);
        return -1;
    }

    if (unlink(link_name) != 0) {
        perror("unlink symlink");
        return -1;
    }

    printf("Symlink removed: %s\n", link_name);
    return 0;
}

/* ------------------------------------------------------------------ */
/*  list_active_links                                                   */
/* ------------------------------------------------------------------ */

void list_active_links(void) {
    DIR *dir = opendir(".");
    if (!dir) { perror("opendir"); return; }

    struct dirent *entry;
    int found = 0;

    while ((entry = readdir(dir)) != NULL) {
        /* Only process entries that start with "active_reports-" */
        if (strncmp(entry->d_name, "active_reports-", 15) != 0)
            continue;

        found = 1;
        struct stat lst;

        /* lstat: inspect the link itself */
        if (lstat(entry->d_name, &lst) != 0) {
            fprintf(stderr, "  [ERROR] Cannot lstat '%s'\n", entry->d_name);
            continue;
        }

        if (!S_ISLNK(lst.st_mode)) {
            printf("  [NOT A LINK] %s\n", entry->d_name);
            continue;
        }

        /* Read the link target */
        char target[256];
        ssize_t len = readlink(entry->d_name, target, sizeof(target) - 1);
        if (len < 0) {
            perror("readlink");
            continue;
        }
        target[len] = '\0';

        /* stat() follows the link — if it fails the link is dangling */
        struct stat st;
        if (stat(entry->d_name, &st) != 0) {
            printf("  [DANGLING]  %s -> %s (target does not exist)\n",
                   entry->d_name, target);
        } else {
            printf("  [OK]        %s -> %s\n", entry->d_name, target);
        }
    }

    closedir(dir);

    if (!found)
        printf("  (no active_reports-* symlinks found)\n");
}
