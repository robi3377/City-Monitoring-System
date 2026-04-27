#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "district.h"

/* Returns 1 if the district directory already exists, 0 otherwise */
int district_exists(const char *district_id) {
    struct stat st;
    return (stat(district_id, &st) == 0 && S_ISDIR(st.st_mode));
}

/* Creates the district directory and its three required files.
   Returns 0 on success, -1 on error. */
int district_create(const char *district_id) {
    char path[256];

    /* 1. Create directory with 750 */
    if (mkdir(district_id, 0750) != 0) {
        perror("mkdir");
        return -1;
    }
    chmod(district_id, 0750); /* enforce — mkdir may apply umask */

    /* 2. reports.dat — 664 */
    snprintf(path, sizeof(path), "%s/reports.dat", district_id);
    int fd = open(path, O_CREAT | O_WRONLY, 0664);
    if (fd < 0) { perror("open reports.dat"); return -1; }
    close(fd);
    chmod(path, 0664);

    /* 3. district.cfg — 640 (write default threshold) */
    snprintf(path, sizeof(path), "%s/district.cfg", district_id);
    fd = open(path, O_CREAT | O_WRONLY, 0640);
    if (fd < 0) { perror("open district.cfg"); return -1; }
    const char *default_cfg = "threshold=1\n";
    write(fd, default_cfg, strlen(default_cfg));
    close(fd);
    chmod(path, 0640);

    /* 4. logged_district — 644 */
    snprintf(path, sizeof(path), "%s/logged_district", district_id);
    fd = open(path, O_CREAT | O_WRONLY, 0644);
    if (fd < 0) { perror("open logged_district"); return -1; }
    close(fd);
    chmod(path, 0644);

    printf("District '%s' created.\n", district_id);
    return 0;
}
