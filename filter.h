#ifndef FILTER_H
#define FILTER_H

#include "report.h"

/*
 * Splits a "field:operator:value" string into its three parts.
 * field, op, value must point to buffers of at least 32 bytes each.
 * Returns 0 on success, -1 if the format is invalid.
 *
 * Generated with AI assistance (see ai_usage.md), reviewed and
 * integrated by the student.
 */
int parse_condition(const char *input, char *field, char *op, char *value);

/*
 * Returns 1 if report r satisfies the condition described by
 * field/op/value, 0 otherwise.
 *
 * Generated with AI assistance (see ai_usage.md), reviewed and
 * integrated by the student.
 */
int match_condition(Report *r, const char *field, const char *op, const char *value);

/* Run the full filter operation on a district. */
int op_filter(const char *district_id, const char *role,
              char conditions[][64], int num_conditions);

#endif
