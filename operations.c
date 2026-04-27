#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <time.h>

#include "report.h"
#include "permissions.h"
#include "utils.h"
#include "district.h"
#include "logging.h"
#include "symlinks.h"
#include "operations.h"

/* ------------------------------------------------------------------ */
/*  Internal helpers                                                    */
/* ------------------------------------------------------------------ */

static void build_reports_path(const char *district_id, char *buf, size_t size) {
    snprintf(buf, size, "%s/reports.dat", district_id);
}

static int count_reports(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return (int)(st.st_size / sizeof(Report));
}

static void prompt_report(Report *r, const char *user, int new_id) {
    r->id        = new_id;
    r->timestamp = time(NULL);
    strncpy(r->inspector, user, INSPECTOR_LEN - 1);
    r->inspector[INSPECTOR_LEN - 1] = '\0';

    printf("  Latitude  : ");
    scanf("%lf", &r->latitude);
    printf("  Longitude : ");
    scanf("%lf", &r->longitude);

    printf("  Category (road/lighting/flooding/other): ");
    scanf("%31s", r->category);

    printf("  Severity (1=minor 2=moderate 3=critical): ");
    scanf("%d", &r->severity);
    if (r->severity < 1 || r->severity > 3) {
        fprintf(stderr, "WARNING: severity out of range, defaulting to 1.\n");
        r->severity = 1;
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);

    printf("  Description: ");
    fgets(r->description, DESC_LEN, stdin);
    size_t len = strlen(r->description);
    if (len > 0 && r->description[len - 1] == '\n')
        r->description[len - 1] = '\0';
}

static void print_report(const Report *r) {
    char timebuf[64];
    struct tm *tm_info = localtime(&r->timestamp);
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", tm_info);

    printf("  ID          : %d\n",    r->id);
    printf("  Inspector   : %s\n",    r->inspector);
    printf("  GPS         : %.6f, %.6f\n", r->latitude, r->longitude);
    printf("  Category    : %s\n",    r->category);
    printf("  Severity    : %d\n",    r->severity);
    printf("  Timestamp   : %s\n",    timebuf);
    printf("  Description : %s\n",    r->description);
}

/* ------------------------------------------------------------------ */
/*  op_add                                                              */
/* ------------------------------------------------------------------ */

int op_add(const char *district_id, const char *role, const char *user) {
    char path[256];
    build_reports_path(district_id, path, sizeof(path));

    if (!district_exists(district_id)) {
        if (district_create(district_id) != 0)
            return -1;
    }

    if (check_permission(path, role, ACCESS_WRITE) != 0)
        return -1;

    int new_id = count_reports(path) + 1;

    Report r;
    memset(&r, 0, sizeof(r));

    printf("--- New report for district '%s' (ID will be %d) ---\n",
           district_id, new_id);
    prompt_report(&r, user, new_id);

    int fd = open(path, O_WRONLY | O_APPEND);
    if (fd < 0) { perror("open reports.dat"); return -1; }

    ssize_t written = write(fd, &r, sizeof(Report));
    close(fd);

    if (written != (ssize_t)sizeof(Report)) {
        fprintf(stderr, "ERROR: Failed to write full report record.\n");
        return -1;
    }

    chmod(path, 0664);
    create_active_link(district_id);

    char action[128];
    snprintf(action, sizeof(action), "add report_id=%d", new_id);
    log_action(district_id, role, user, action);

    printf("Report %d added to district '%s'.\n", new_id, district_id);
    return new_id;
}

/* ------------------------------------------------------------------ */
/*  op_list                                                             */
/* ------------------------------------------------------------------ */

int op_list(const char *district_id, const char *role) {
    char path[256];
    build_reports_path(district_id, path, sizeof(path));

    if (!district_exists(district_id)) {
        fprintf(stderr, "ERROR: District '%s' does not exist.\n", district_id);
        return -1;
    }

    if (check_permission(path, role, ACCESS_READ) != 0)
        return -1;

    struct stat st;
    if (stat(path, &st) != 0) { perror("stat"); return -1; }

    char perm_str[10];
    mode_to_string(st.st_mode, perm_str);

    char timebuf[64];
    struct tm *tm_info = localtime(&st.st_mtime);
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", tm_info);

    printf("=== District: %s ===\n", district_id);
    printf("File     : %s\n", path);
    printf("Perms    : %s\n", perm_str);
    printf("Size     : %lld bytes\n", (long long)st.st_size);
    printf("Modified : %s\n", timebuf);

    int total = count_reports(path);
    printf("Records  : %d\n\n", total);

    if (total == 0) {
        printf("(no reports)\n");
        return 0;
    }

    int fd = open(path, O_RDONLY);
    if (fd < 0) { perror("open reports.dat"); return -1; }

    Report r;
    int count = 0;
    while (read(fd, &r, sizeof(Report)) == (ssize_t)sizeof(Report)) {
        printf("--- Report %d ---\n", r.id);
        print_report(&r);
        printf("\n");
        count++;
    }
    close(fd);

    return count;
}

/* ------------------------------------------------------------------ */
/*  op_view                                                             */
/* ------------------------------------------------------------------ */

int op_view(const char *district_id, const char *role, int report_id) {
    char path[256];
    build_reports_path(district_id, path, sizeof(path));

    if (!district_exists(district_id)) {
        fprintf(stderr, "ERROR: District '%s' does not exist.\n", district_id);
        return -1;
    }

    if (check_permission(path, role, ACCESS_READ) != 0)
        return -1;

    int fd = open(path, O_RDONLY);
    if (fd < 0) { perror("open reports.dat"); return -1; }

    Report r;
    int found = 0;

    while (read(fd, &r, sizeof(Report)) == (ssize_t)sizeof(Report)) {
        if (r.id == report_id) {
            printf("=== Report %d - District '%s' ===\n", report_id, district_id);
            print_report(&r);
            found = 1;
            break;
        }
    }
    close(fd);

    if (!found) {
        fprintf(stderr, "ERROR: Report %d not found in district '%s'.\n",
                report_id, district_id);
        return -1;
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/*  op_remove_report                                                    */
/* ------------------------------------------------------------------ */

int op_remove_report(const char *district_id, const char *role,
                     const char *user, int report_id) {
    if (strcmp(role, "manager") != 0) {
        fprintf(stderr, "ERROR: Only managers can remove reports.\n");
        return -1;
    }

    char path[256];
    build_reports_path(district_id, path, sizeof(path));

    if (!district_exists(district_id)) {
        fprintf(stderr, "ERROR: District '%s' does not exist.\n", district_id);
        return -1;
    }

    if (check_permission(path, role, ACCESS_WRITE) != 0)
        return -1;

    int total = count_reports(path);
    if (total == 0) {
        fprintf(stderr, "ERROR: No reports in district '%s'.\n", district_id);
        return -1;
    }

    /* Read all records into memory */
    Report *records = malloc((size_t)total * sizeof(Report));
    if (!records) { perror("malloc"); return -1; }

    int fd = open(path, O_RDONLY);
    if (fd < 0) { perror("open reports.dat"); free(records); return -1; }

    int found_idx = -1;
    for (int i = 0; i < total; i++) {
        if (read(fd, &records[i], sizeof(Report)) != (ssize_t)sizeof(Report)) {
            fprintf(stderr, "ERROR: Unexpected read error at record %d.\n", i);
            close(fd);
            free(records);
            return -1;
        }
        if (records[i].id == report_id)
            found_idx = i;
    }
    close(fd);

    if (found_idx < 0) {
        fprintf(stderr, "ERROR: Report %d not found in district '%s'.\n",
                report_id, district_id);
        free(records);
        return -1;
    }

    /* Reopen for writing — shift subsequent records one position earlier */
    fd = open(path, O_WRONLY);
    if (fd < 0) { perror("open reports.dat for write"); free(records); return -1; }

    for (int i = found_idx; i < total - 1; i++) {
        off_t offset = (off_t)i * (off_t)sizeof(Report);
        if (lseek(fd, offset, SEEK_SET) < 0) {
            perror("lseek");
            close(fd);
            free(records);
            return -1;
        }
        if (write(fd, &records[i + 1], sizeof(Report)) != (ssize_t)sizeof(Report)) {
            fprintf(stderr, "ERROR: Write failed during record shift.\n");
            close(fd);
            free(records);
            return -1;
        }
    }

    /* Truncate to remove the last (now duplicate) slot */
    off_t new_size = (off_t)(total - 1) * (off_t)sizeof(Report);
    if (ftruncate(fd, new_size) != 0) {
        perror("ftruncate");
        close(fd);
        free(records);
        return -1;
    }

    close(fd);
    free(records);

    struct stat st;
    stat(path, &st);
    printf("Report %d removed. File is now %lld bytes (%d records).\n",
           report_id, (long long)st.st_size, total - 1);

    char action[128];
    snprintf(action, sizeof(action), "remove_report report_id=%d", report_id);
    log_action(district_id, role, user, action);

    return 0;
}

/* ------------------------------------------------------------------ */
/*  op_update_threshold                                                 */
/* ------------------------------------------------------------------ */

int op_update_threshold(const char *district_id, const char *role,
                        const char *user, int threshold) {
    if (strcmp(role, "manager") != 0) {
        fprintf(stderr, "ERROR: Only managers can update the threshold.\n");
        return -1;
    }

    if (threshold < 1 || threshold > 3) {
        fprintf(stderr, "ERROR: Threshold must be 1, 2, or 3.\n");
        return -1;
    }

    char path[256];
    snprintf(path, sizeof(path), "%s/district.cfg", district_id);

    if (!district_exists(district_id)) {
        fprintf(stderr, "ERROR: District '%s' does not exist.\n", district_id);
        return -1;
    }

    /* Verify district.cfg has exactly 640 before writing */
    struct stat st;
    if (stat(path, &st) != 0) { perror("stat district.cfg"); return -1; }

    mode_t expected = S_IRUSR | S_IWUSR | S_IRGRP;  /* 0640 */
    mode_t actual   = st.st_mode & 0777;

    if (actual != expected) {
        char perm_str[10];
        mode_to_string(st.st_mode, perm_str);
        fprintf(stderr,
                "ERROR: district.cfg has permissions %s (expected rw-r-----). "
                "Refusing to write.\n", perm_str);
        return -1;
    }

    int fd = open(path, O_WRONLY | O_TRUNC);
    if (fd < 0) { perror("open district.cfg"); return -1; }

    char buf[32];
    snprintf(buf, sizeof(buf), "threshold=%d\n", threshold);
    write(fd, buf, strlen(buf));
    close(fd);

    printf("Threshold for district '%s' updated to %d.\n", district_id, threshold);

    char action[128];
    snprintf(action, sizeof(action), "update_threshold value=%d", threshold);
    log_action(district_id, role, user, action);

    return 0;
}
