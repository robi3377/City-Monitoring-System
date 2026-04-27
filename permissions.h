#ifndef PERMISSIONS_H
#define PERMISSIONS_H

/* Check whether the declared role has the required access on a file.
   Prints a diagnostic and returns -1 if access would be denied.
   Returns 0 if access is permitted. */

#define ACCESS_READ  1
#define ACCESS_WRITE 2

int check_permission(const char *filepath, const char *role, int access_type);

#endif
