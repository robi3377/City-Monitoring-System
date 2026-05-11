#ifndef OPERATIONS_H
#define OPERATIONS_H

int op_add(const char *district_id, const char *role, const char *user);
int op_list(const char *district_id, const char *role);
int op_view(const char *district_id, const char *role, int report_id);
int op_remove_report(const char *district_id, const char *role,
                     const char *user, int report_id);
int op_update_threshold(const char *district_id, const char *role,
                        const char *user, int threshold);
int op_remove_district(const char *district_id, const char *role,
                       const char *user);

#endif
