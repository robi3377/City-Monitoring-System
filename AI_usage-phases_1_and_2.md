# AI Usage Documentation — Phases 1 and 2

## Tool Used
Claude (Anthropic) — accessed via claude.ai chat interface.

---

# Phase 1 — Filter Command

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
`strcmp()` and comparing the result to 0.

**What I changed:**

- The original returned 0 silently for unrecognised field names. I added a
  `fprintf(stderr, ...)` call so unknown fields are visible during debugging.
- The original used `atoi()` for `timestamp`. I changed it to `atol()` and
  `long` since `time_t` is 64-bit and `atoi()` would silently truncate.
- Added null-pointer guards at the top of the function.

**What I learned:**

Using `atoi()` for `time_t` values is wrong on 64-bit systems because `time_t`
is a `long` and values since epoch exceed `INT_MAX`. The AI defaulted to
`atoi()` without considering the type width. Recognising this required thinking
about the actual range of `time_t` and what `atoi()` does with large values.

---

## Filter Loop — Written by Student

The `op_filter()` function in `filter.c` that calls both functions was written
entirely by the student. It:
1. Calls `parse_condition()` for each condition string up front.
2. Opens `reports.dat` and reads records one at a time with `read()`.
3. For each record, calls `match_condition()` for every condition and prints
   the record only if all return 1 (implicit AND).
4. Reports the total match count at the end.

---

# Phase 2 — Processes and Signals

## Where AI Was Used in Phase 2

AI assistance was used in one specific area of Phase 2: understanding the
correct approach for async-signal-safe code in signal handlers.

---

## Prompt 3 — Signal handler safety

**Prompt given:**

> In C on Linux, I have a signal handler for SIGUSR1 that needs to print a
> message to stdout. Is printf() safe to call from inside a signal handler?
> What should I use instead, and why?

**What was generated:**

The AI explained that `printf()` is not async-signal-safe because it uses
internal locks and buffered I/O that can deadlock if a signal interrupts a
`printf()` call in the main program. It recommended using `write()` with
`STDOUT_FILENO` instead, and using a `volatile sig_atomic_t` flag for SIGINT
so the main loop can do cleanup safely rather than doing it inside the handler.

**What I used from this:**

- Used `write(STDOUT_FILENO, msg, strlen(msg))` inside `handle_sigusr1()`
  instead of `printf()`.
- Used `volatile sig_atomic_t g_shutdown = 0` as a flag set in `handle_sigint()`
  with the actual cleanup (`unlink`, `printf`) done in `main()` after
  `pause()` returns.

**What I verified independently:**

- Confirmed `write()` is listed as async-signal-safe in the POSIX standard
  (`man 7 signal-safety`).
- Confirmed `strlen()` is also safe to call in a handler since it does not
  use global state or locking.
- Verified that `SA_RESTART` on `SIGUSR1` but not on `SIGINT` is the correct
  combination: `SIGUSR1` should not interrupt the `pause()` loop abnormally,
  but `SIGINT` must cause `pause()` to return `EINTR` so the `while(!g_shutdown)`
  loop can check the flag and exit.

**What I changed from what the AI described:**

The AI described setting `SA_RESTART` on all handlers. I understood that this
would cause `pause()` to restart automatically after `SIGINT`, meaning the
loop would never see `g_shutdown = 1` and the program would never exit. I
removed `SA_RESTART` from the `SIGINT` handler to fix this.

**What I learned:**

`SA_RESTART` is not always what you want. For signals intended to interrupt
blocking calls (like `pause()` or `read()`), you need the syscall to fail
with `EINTR` so the program can react. Understanding the difference between
restarting and interrupting was the key insight here.

---

## Phase 2 Code Written Entirely by Student

All of the following was written by the student without AI assistance:

- `monitor_reports.c` — main structure, PID file write/delete with
  `open()`/`write()`/`unlink()`, `sigaction()` registration for both signals,
  `pause()` main loop.
- `notify_monitor()` in `operations.c` — reading `.monitor_pid` with
  `open()`/`read()`, calling `kill()` with `SIGUSR1`, logging success or
  failure to `logged_district` with specific messages for each error case
  (file missing, unreadable, invalid PID, kill failed).
- `op_remove_district()` in `operations.c` — `fork()`, `execvp("rm", ...)`,
  `waitpid()` with `WIFEXITED`/`WEXITSTATUS` checks, symlink cleanup.
- Updates to `main.c` for `--remove_district` routing.
- Updates to `Makefile` to build both `city_manager` and `monitor_reports`.

---

## Summary Table

| Part | Author | Notes |
|---|---|---|
| `parse_condition()` | AI + student | Student fixed sizeof bug, added guards |
| `match_condition()` | AI + student | Student fixed time_t type, added warning |
| `op_filter()` loop | Student | Entirely student-written |
| Signal handler safety approach | AI consulted | Student verified and adapted |
| `monitor_reports.c` | Student | Entirely student-written |
| `notify_monitor()` | Student | Entirely student-written |
| `op_remove_district()` | Student | Entirely student-written |
| All other Phase 1 + 2 code | Student | Entirely student-written |
