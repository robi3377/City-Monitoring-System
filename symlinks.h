#ifndef SYMLINKS_H
#define SYMLINKS_H

/* Create (or refresh) the active_reports-<district_id> symlink
   in the current directory pointing to <district_id>/reports.dat.
   Uses lstat() to detect existing links and dangling links. */
int create_active_link(const char *district_id);

/* Remove the active_reports-<district_id> symlink if it exists. */
int remove_active_link(const char *district_id);

/* Scan and report all active_reports-* symlinks, noting dangling ones. */
void list_active_links(void);

#endif
