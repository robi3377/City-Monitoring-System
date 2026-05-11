#ifndef PERMISSIONS_H
#define PERMISSIONS_H

#define ACCESS_READ  1
#define ACCESS_WRITE 2

int check_permission(const char *filepath, const char *role, int access_type);

#endif
