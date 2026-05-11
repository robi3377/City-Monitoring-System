#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include "symlinks.h"

int create_active_link(const char *district_id) {
    char link_name[256];
    char target[256];
    snprintf(link_name, sizeof(link_name), "active_reports-%s", district_id);
    snprintf(target,    sizeof(target),    "%s/reports.dat",     district_id);

    struct stat lst;
    if (lstat(link_name, &lst) == 0) {
        if (S_ISLNK(lst.st_mode))
            unlink(link_name);
        else {
            fprintf(stderr, "WARNING: '%s' exists and is not a symlink.\n", link_name);
            return -1;
        }
    }
    if (symlink(target, link_name) != 0) { perror("symlink"); return -1; }
    printf("Symlink created: %s -> %s\n", link_name, target);
    return 0;
}

int remove_active_link(const char *district_id) {
    char link_name[256];
    snprintf(link_name, sizeof(link_name), "active_reports-%s", district_id);
    struct stat lst;
    if (lstat(link_name, &lst) != 0) return 0;
    if (!S_ISLNK(lst.st_mode)) {
        fprintf(stderr, "WARNING: '%s' is not a symlink.\n", link_name);
        return -1;
    }
    if (unlink(link_name) != 0) { perror("unlink symlink"); return -1; }
    printf("Symlink removed: %s\n", link_name);
    return 0;
}

void list_active_links(void) {
    DIR *dir = opendir(".");
    if (!dir) { perror("opendir"); return; }
    struct dirent *entry;
    int found = 0;
    while ((entry = readdir(dir)) != NULL) {
        if (strncmp(entry->d_name, "active_reports-", 15) != 0) continue;
        found = 1;
        struct stat lst;
        if (lstat(entry->d_name, &lst) != 0) {
            fprintf(stderr, "  [ERROR] Cannot lstat '%s'\n", entry->d_name);
            continue;
        }
        if (!S_ISLNK(lst.st_mode)) { printf("  [NOT A LINK] %s\n", entry->d_name); continue; }
        char target[256];
        ssize_t len = readlink(entry->d_name, target, sizeof(target) - 1);
        if (len < 0) { perror("readlink"); continue; }
        target[len] = '\0';
        struct stat st;
        if (stat(entry->d_name, &st) != 0)
            printf("  [DANGLING]  %s -> %s (target does not exist)\n", entry->d_name, target);
        else
            printf("  [OK]        %s -> %s\n", entry->d_name, target);
    }
    closedir(dir);
    if (!found) printf("  (no active_reports-* symlinks found)\n");
}
