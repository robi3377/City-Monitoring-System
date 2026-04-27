# AI Usage Documentation — Phase 1 Filter Command

## Tool Used
Claude (Anthropic) — accessed via claude.ai chat interface.

---

## Context Given to the AI

Before asking for the functions, I described the project context:
- The program stores fixed-size binary `Report` records in a file called `reports.dat`.
- Each record has the following fields and C types:

```c
typedef struct {
    int    id;
    char   inspector[64];
    double latitude;
    double longitude;
    char   category[32];
    int    severity;      // 1=minor, 2=moderate, 3=critical
    time_t timestamp;
    char   description[256];
} Report;
```

- Conditions are passed as strings in the format `field:operator:value`.
- Supported fields: `severity`, `category`, `inspector`, `timestamp`.
- Supported operators: `==`, `!=`, `<`, `<=`, `>`, `>=`.

---

## Prompt 1 — parse_condition

**Prompt given:**

> I have a C program that receives filter conditions as strings in the format
> `field:operator:value`. For example: `severity:>=:2` or `category:==:road`.
> The operator can be 1 or 2 characters (==, !=, <, <=, >, >=).
> Please generate a C function with this signature:
>
> `int parse_condition(const char *input, char *field, char *op, char *value);`
>
> It should split the string into its three parts. field, op, and value are
> output buffers of at least 32 bytes each. Return 0 on success, -1 on error.

**What was generated:**

The AI produced a function that used `strchr()` to find the first and second
colon, then used pointer arithmetic and `strncpy()` to extract the three parts.
It included basic length validation and null-termination.

**What I changed:**

- Added an explicit check that `field_len`, `op_len`, and `value_len` are
  non-zero before copying, which the original did not include.
- Changed the value buffer copy limit from `sizeof(value)` (which would give
  the size of a pointer, not the buffer) to the literal `63` to match the
  actual 64-byte buffer declared in the filter loop.
- Added a guard for `op_len >= 4` to prevent buffer overflows from malformed
  inputs like `field:====:value`.

**What I learned:**

The AI used `sizeof(value)` on a `char *` parameter, which gives the pointer
size (8 bytes on 64-bit), not the buffer size. This is a classic C pitfall that
the AI did not handle correctly. I had to understand pointer vs array sizing to
catch and fix this.

---

## Prompt 2 — match_condition

**Prompt given:**

> Using the same Report struct (fields: id int, inspector char[64],
> latitude/longitude double, category char[32], severity int, timestamp time_t,
> description char[256]), generate a C function:
>
> `int match_condition(Report *r, const char *field, const char *op, const char *value);`
>
> It should return 1 if the report satisfies the condition, 0 otherwise.
> For numeric fields (severity, timestamp), convert value with atoi/atol before
> comparing. For string fields (category, inspector), use strcmp().
> Support all six operators: ==, !=, <, <=, >, >=.

**What was generated:**

The AI produced a function with two sections: one for numeric fields using
`atoi()`/`atol()` and integer comparisons, and one for string fields using
`strcmp()` and comparing the result to 0. The structure was correct and clean.

**What I changed:**

- The original used a single `if-else if` chain that returned 0 at the end if
  the operator was unrecognised, but did not print any warning. I added a
  `fprintf(stderr, ...)` call so unrecognised field names are visible during
  debugging.
- The original did not handle `timestamp` as a separate case — it grouped it
  with `severity` using `atoi()`. I changed the timestamp branch to use
  `atol()` and `long` instead of `int`, since `time_t` is typically 64-bit and
  `atoi()` would silently truncate large values.
- Added null-pointer guards at the top of the function.

**What I learned:**

Using `atoi()` for `time_t` values is wrong on 64-bit systems because `time_t`
is a `long` and UNIX timestamps since 2001 exceed `INT_MAX` when interpreted
as raw seconds since epoch for some calculations. The AI defaulted to `atoi()`
without considering the type width. Recognising this required me to think about
the actual range of `time_t` values and what `atoi()` does with them.

---

## Filter Loop — Written by Student

The `op_filter()` function in `filter.c` that calls these two functions was
written entirely by me. It:
1. Calls `parse_condition()` for each condition string up front and stores the
   results in local arrays.
2. Opens `reports.dat` and reads records one at a time with `read()`.
3. For each record, calls `match_condition()` for every condition and prints
   the record only if all conditions return 1 (implicit AND).
4. Reports the total match count at the end.

---

## Summary of AI Contribution vs Student Contribution

| Part                  | Author         | Notes                              |
|-----------------------|----------------|------------------------------------|
| `parse_condition()`   | AI + student   | Student fixed sizeof bug and added guards |
| `match_condition()`   | AI + student   | Student fixed time_t type and added warning |
| `op_filter()` loop    | Student        | Entirely student-written           |
| Integration in main   | Student        | Entirely student-written           |
