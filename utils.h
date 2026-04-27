#ifndef UTILS_H
#define UTILS_H

#include <sys/stat.h>

/* Fills buf with a 9-char symbolic permission string e.g. "rw-rw-r--"
   buf must be at least 10 bytes (9 chars + null terminator). */
void mode_to_string(mode_t mode, char *buf);

#endif
