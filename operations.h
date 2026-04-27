#ifndef OPERATIONS_H
#define OPERATIONS_H

/* Add a new report. Returns new report ID on success, -1 on error. */
int op_add(const char *district_id, const char *role, const char *user);

/* List all reports + file metadata. */
int op_list(const char *district_id, const char *role);

/* Print full details of a single report by ID. */
int op_view(const char *district_id, const char *role, int report_id);

/* Remove a single report. Manager only. Uses lseek + ftruncate. */
int op_remove_report(const char *district_id, const char *role,
                     const char *user, int report_id);

/* Update severity threshold in district.cfg. Manager only. */
int op_update_threshold(const char *district_id, const char *role,
                        const char *user, int threshold);

#endif
