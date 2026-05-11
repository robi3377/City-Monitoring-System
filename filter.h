#ifndef FILTER_H
#define FILTER_H

#include "report.h"

int parse_condition(const char *input, char *field, char *op, char *value);
int match_condition(Report *r, const char *field, const char *op, const char *value);
int op_filter(const char *district_id, const char *role,
              char conditions[][64], int num_conditions);

#endif
