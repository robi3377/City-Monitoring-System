#ifndef LOGGING_H
#define LOGGING_H

/* Append a timestamped entry to the district's logged_district file.
   Checks write permission before writing (manager only per spec).
   If role is inspector, logs to stdout only with a note. */
void log_action(const char *district_id, const char *role,
                const char *user, const char *action);

#endif
