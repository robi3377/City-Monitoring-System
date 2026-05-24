/*
 * scorer.c — Phase 3
 *
 * Usage: scorer <district_id>
 *
 * Reads <district_id>/reports.dat, computes the workload score for each
 * inspector (sum of severity levels across all their reports), and prints
 * a plain-text summary to stdout.
 *
 * stdout is redirected to a pipe by city_hub using dup2().
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#define INSPECTOR_LEN  64
#define CATEGORY_LEN   32
#define DESC_LEN       256
#define MAX_INSPECTORS 64

typedef struct {
    int    id;
    char   inspector[INSPECTOR_LEN];
    double latitude;
    double longitude;
    char   category[CATEGORY_LEN];
    int    severity;
    long   timestamp;   /* time_t stored as long */
    char   description[DESC_LEN];
} Report;

typedef struct {
    char name[INSPECTOR_LEN];
    int  total_score;
    int  report_count;
} InspectorScore;

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: scorer <district_id>\n");
        return 1;
    }

    const char *district_id = argv[1];
    char path[256];
    snprintf(path, sizeof(path), "%s/reports.dat", district_id);

    /* Check district exists */
    struct stat st;
    if (stat(path, &st) != 0) {
        fprintf(stdout, "SCORER_ERROR|%s|Cannot open reports.dat\n", district_id);
        fflush(stdout);
        return 1;
    }

    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        fprintf(stdout, "SCORER_ERROR|%s|Cannot open reports.dat\n", district_id);
        fflush(stdout);
        return 1;
    }

    /* Accumulate scores per inspector */
    InspectorScore scores[MAX_INSPECTORS];
    int num_inspectors = 0;
    Report r;

    while (read(fd, &r, sizeof(Report)) == (ssize_t)sizeof(Report)) {
        /* Find or create inspector entry */
        int idx = -1;
        for (int i = 0; i < num_inspectors; i++) {
            if (strcmp(scores[i].name, r.inspector) == 0) {
                idx = i;
                break;
            }
        }
        if (idx < 0) {
            if (num_inspectors >= MAX_INSPECTORS) {
                fprintf(stderr, "scorer: too many inspectors\n");
                break;
            }
            idx = num_inspectors++;
            strncpy(scores[idx].name, r.inspector, INSPECTOR_LEN - 1);
            scores[idx].name[INSPECTOR_LEN - 1] = '\0';
            scores[idx].total_score  = 0;
            scores[idx].report_count = 0;
        }
        scores[idx].total_score  += r.severity;
        scores[idx].report_count += 1;
    }
    close(fd);

    /* Print results — one line per inspector, parseable by city_hub */
    if (num_inspectors == 0) {
        printf("SCORER_RESULT|%s|NO_REPORTS\n", district_id);
    } else {
        for (int i = 0; i < num_inspectors; i++) {
            printf("SCORER_RESULT|%s|%s|score=%d|reports=%d\n",
                   district_id,
                   scores[i].name,
                   scores[i].total_score,
                   scores[i].report_count);
        }
    }
    fflush(stdout);
    return 0;
}
