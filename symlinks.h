#ifndef SYMLINKS_H
#define SYMLINKS_H

int  create_active_link(const char *district_id);
int  remove_active_link(const char *district_id);
void list_active_links(void);

#endif
