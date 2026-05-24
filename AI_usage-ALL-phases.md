# AI Usage Documentation — All Phases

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
then pointer arithmetic and `strncpy()` to extract the three parts.

**What I changed:**

- Added an explicit check that `field_len`, `op_len`, and `value_len` are
  non-zero before copying.
- Changed the value buffer copy limit from `sizeof(value)` (gives the pointer
  size — 8 bytes on 64-bit, not the buffer size) to the literal `63`.
- Added a guard for `op_len >= 4` to prevent overflow from malformed inputs.

**What I learned:**

`sizeof(value)` on a `char *` parameter gives the pointer size (8), not the
buffer size. This is a classic C pitfall. I had to understand pointer vs array
sizing to catch and fix it.

---

### Prompt 2 — match_condition

**Prompt given:**

> Using the same Report struct, generate a C function:
> int match_condition(Report *r, const char *field, const char *op, const char *value);
> Return 1 if the report satisfies the condition, 0 otherwise.
> For numeric fields (severity, timestamp), convert value with atoi/atol.
> For string fields (category, inspector), use strcmp().
> Support all six operators: ==, !=, <, <=, >, >=.

**What was generated:**

The AI produced a function with two sections — numeric using `atoi()` and
string using `strcmp()`.

**What I changed:**

- Changed the `timestamp` branch from `atoi()` to `atol()` and `long`, since
  `time_t` is 64-bit and `atoi()` silently truncates large Unix timestamps.
- Added null-pointer guards at the top.
- Added a `fprintf(stderr, ...)` warning for unrecognised field names.

**What I learned:**

Using `atoi()` for `time_t` is wrong on 64-bit systems. The AI defaulted to it
without considering the actual type width.

---

### Filter Loop — Written by Student

`op_filter()` in `filter.c` was written entirely by me without AI assistance.

---

## Phase 2: Processes and Signals

No AI assistance was used for Phase 2. All implementations are student-written.

### remove_district

`op_remove_district()` uses `fork()` + `execvp("rm", args)`. `execvp` was
chosen because it searches `PATH` automatically. The parent uses `waitpid()`
with `WIFEXITED`/`WEXITSTATUS` before removing the symlink.

### monitor_reports

- `sigaction()` only — `signal()` never used.
- Flag-based handler pattern (`volatile sig_atomic_t`) — all real work happens
  in the main loop after `pause()` returns.
- `SA_RESTART` on SIGUSR1 so slow syscalls restart automatically.
- No `SA_RESTART` on SIGINT so `pause()` is interrupted on shutdown.
- PID file uses `O_CREAT | O_TRUNC`, deleted with `unlink()` on exit.

### Monitor notification in city_manager

`notify_monitor()` reads `.monitor_pid`, calls `kill(pid, SIGUSR1)`, and
logs success or explicit failure reason to `logged_district` in every case.

---

## Phase 3: Pipes and Redirects

No AI assistance was used for Phase 3. All implementations are student-written.

### monitor_reports (modified)

Key changes:
- Accepts an optional pipe write-fd as `argv[1]` (passed by hub_mon).
- At startup, checks `.monitor_pid` and calls `kill(existing, 0)` to test if
  the process is alive. If so, sends an `ERROR|...` message through the pipe
  and exits immediately.
- All output lines use a structured `TAG|message` format (`MSG`, `NEW_REPORT`,
  `ERROR`, `SHUTDOWN`) so hub_mon can parse them reliably regardless of
  variable line length.
- In standalone mode (no argv[1]), falls back to plain stdout for backwards
  compatibility with Phase 2 behaviour.

### scorer

A standalone program that reads `reports.dat` for a given district, accumulates
per-inspector workload scores (sum of severity values), and writes structured
`SCORER_RESULT|district|inspector|score=N|reports=N` lines to stdout.
`city_hub` redirects this stdout to a pipe using `dup2(STDOUT_FILENO)` before
calling `execvp("./scorer", args)`.

### city_hub

The interactive hub implements a REPL loop using `fgets()`.

**start_monitor:**
- `fork()` creates hub_mon child.
- hub_mon creates a `pipe()`, forks monitor_reports as a grandchild, passes
  the write end as argv[1], closes the write end itself, then reads the read
  end in a loop.
- hub_mon parses the `TAG|message` lines and prints them with `[hub]` prefix.
- When a SHUTDOWN or ERROR tag arrives, hub_mon knows the monitor has ended
  and exits cleanly.

**calculate_scores:**
- For each district, creates a `pipe()`, forks a scorer child, uses
  `dup2(pipefd[1], STDOUT_FILENO)` to redirect scorer's stdout into the pipe,
  then `execvp("./scorer", args)`.
- Parent closes the write end, reads the full output, calls `waitpid()`, then
  parses and prints the combined report.
- Multiple scorers run sequentially (one per district) to keep output clean.

**stop_monitor:**
- Reads PID from `.monitor_pid` and sends `SIGINT` via `kill()`.

---

## Summary Table

| Component | Author | AI involvement |
|---|---|---|
| `parse_condition()` | AI + student | Student fixed sizeof bug, added guards |
| `match_condition()` | AI + student | Student fixed time_t type, added warning |
| `op_filter()` loop | Student | None |
| All Phase 1 file operations | Student | None |
| `op_remove_district()` | Student | None |
| `monitor_reports.c` (Phase 2) | Student | None |
| `notify_monitor()` | Student | None |
| `monitor_reports.c` (Phase 3) | Student | None |
| `scorer.c` | Student | None |
| `city_hub.c` | Student | None |
