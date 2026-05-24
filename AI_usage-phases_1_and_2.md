# AI Usage Documentation — Phases 1 and 2

## Tool Used
Claude (Anthropic) — accessed via claude.ai chat interface.

---

## Phase 1: Filter Command

### Context Given to the AI

Before asking for the functions, I described the project context:
- The program stores fixed-size binary `Report` records in `reports.dat`.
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

### Prompt 1 — parse_condition

**Prompt given:**

> I have a C program that receives filter conditions as strings in the format
> field:operator:value. For example: severity:>=:2 or category:==:road.
> The operator can be 1 or 2 characters (==, !=, <, <=, >, >=).
> Please generate a C function with this signature:
> int parse_condition(const char *input, char *field, char *op, char *value);
> It should split the string into its three parts. field, op, and value are
> output buffers of at least 32 bytes each. Return 0 on success, -1 on error.

**What was generated:**

The AI produced a function using `strchr()` to find the first and second colon,
then pointer arithmetic and `strncpy()` to extract the three parts. It included
basic length validation and null-termination.

**What I changed:**

- Added an explicit check that `field_len`, `op_len`, and `value_len` are
  non-zero before copying, which the original did not include.
- Changed the value buffer copy limit from `sizeof(value)` (which gives the
  size of a pointer on 64-bit = 8 bytes, not the buffer size) to the literal
  `63` to match the actual 64-byte buffer.
- Added a guard for `op_len >= 4` to prevent overflow from malformed inputs
  like `field:====:value`.

**What I learned:**

The AI used `sizeof(value)` on a `char *` parameter, which gives the pointer
size (8 bytes on 64-bit), not the buffer size. This is a classic C pitfall the
AI did not handle correctly. I had to understand pointer vs array sizing to
catch and fix it.

---

### Prompt 2 — match_condition

**Prompt given:**

> Using the same Report struct, generate a C function:
> int match_condition(Report *r, const char *field, const char *op, const char *value);
> It should return 1 if the report satisfies the condition, 0 otherwise.
> For numeric fields (severity, timestamp), convert value with atoi/atol.
> For string fields (category, inspector), use strcmp().
> Support all six operators: ==, !=, <, <=, >, >=.

**What was generated:**

The AI produced a function with two sections: numeric fields using `atoi()` and
string fields using `strcmp()`. The overall structure was correct and clean.

**What I changed:**

- The original grouped `timestamp` with `severity` and used `atoi()` for both.
  I changed the timestamp branch to use `atol()` and `long`, since `time_t` is
  typically 64-bit and `atoi()` silently truncates large Unix timestamp values.
- Added null-pointer guards at the top of the function.
- Added a `fprintf(stderr, ...)` warning for unrecognised field names.

**What I learned:**

Using `atoi()` for `time_t` is wrong on 64-bit systems because `time_t` is a
`long` and Unix timestamps can exceed `INT_MAX`. The AI defaulted to `atoi()`
without considering the actual type width. Noticing this required understanding
both the C type system and Unix time representation.

---

### Filter Loop — Written by Student

`op_filter()` in `filter.c` was written entirely by me. It:
1. Calls `parse_condition()` for each condition string up front.
2. Opens `reports.dat` and reads records one at a time with `read()`.
3. For each record, calls `match_condition()` for every condition and prints
   matching records only when all conditions return 1 (implicit AND).
4. Reports the total match count at the end.

---

## Phase 2: Processes and Signals

No AI assistance was used for Phase 2 code. All implementations below are
entirely student-written.

---

### remove_district (city_manager)

`op_remove_district()` reasoning:
- Checks role and district existence before acting.
- `fork()` creates a child process. The child calls `execvp("rm", args)` with
  `args = {"rm", "-rf", district_id, NULL}`. `execvp` was chosen because it
  searches `PATH` automatically, avoiding hardcoded paths.
- The parent calls `waitpid()` and checks `WIFEXITED` + `WEXITSTATUS` to
  confirm the child exited cleanly before removing the symlink.

---

### monitor_reports program

Key decisions:
- **`sigaction()` only** — `signal()` is never used, as required by the spec.
- **Flag-based handler pattern** — handlers only set a `volatile sig_atomic_t`
  flag (async-signal-safe). Printing and cleanup happen in the main loop after
  `pause()` returns, where `printf` and `unlink` are safe to call.
- **`SA_RESTART` on SIGUSR1** — slow system calls restart automatically.
- **No `SA_RESTART` on SIGINT** — intentional so that `pause()` is interrupted
  and returns, allowing the loop to detect `got_sigint` and exit cleanly.
- **PID file** — written with `O_CREAT | O_TRUNC` so it always reflects the
  current process. Deleted with `unlink()` on clean exit.

---

### Monitor notification in city_manager (op_add)

`notify_monitor()` in `operations.c`:
1. Opens `.monitor_pid` with `open()` and reads the PID with `read()`.
2. Converts to `pid_t` with `atoi()` and validates it.
3. Calls `kill(monitor_pid, SIGUSR1)`.
4. On any error (file missing, bad PID, `kill` failure), writes an explicit
   failure message to `logged_district`.
5. On success, writes a success acknowledgement with the monitor PID to the log.

The log always records whether the monitor was reachable, satisfying the spec
requirement that the log "must explicitly show that the monitor could not be
informed" on failure.

---

## Summary Table

| Component | Author | AI involvement |
|---|---|---|
| `parse_condition()` | AI + student | Student fixed sizeof bug, added guards |
| `match_condition()` | AI + student | Student fixed time_t type, added warning |
| `op_filter()` loop | Student | None |
| All Phase 1 operations | Student | None |
| `op_remove_district()` | Student | None |
| `monitor_reports.c` | Student | None |
| `notify_monitor()` | Student | None |
