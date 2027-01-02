// SPDX-License-Identifier: MIT

// Shared timing harness. Each implementation provides a table of cases; the
// harness times batches of calls and prints one CSV row per case to stdout.
#ifndef BENCH_H_
#define BENCH_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Inputs: 256 pseudo-random values of mixed magnitude, filled once at start.
// They are volatile so the compiler cannot fold a log call into a constant,
// and they vary from call to call so that identical records cannot make the
// transport compression (TCOBS) or the text length look better than real.
enum { BENCH_VALUE_COUNT = 256 };
extern volatile int32_t bench_values[BENCH_VALUE_COUNT];
#define BENCH_X(i) bench_values[(i) & (BENCH_VALUE_COUNT - 1)]
#define BENCH_Y(i) bench_values[((i) + 85u) & (BENCH_VALUE_COUNT - 1)]
#define BENCH_Z(i) bench_values[((i) + 170u) & (BENCH_VALUE_COUNT - 1)]
extern const char* volatile bench_s;

// bench_run_fn performs exactly `calls` log calls of one case.
typedef void (*bench_run_fn)(unsigned calls);

// bench_drain_fn runs outside the timed region after each batch. It empties
// the implementation's buffer and reports the bytes produced by that batch:
// record bytes as stored in RAM and transport bytes as handed to the output.
typedef void (*bench_drain_fn)(size_t* record_bytes, size_t* transport_bytes);

// bench_case names one semantic test case, for example "value" for "value=%d".
typedef struct {
	const char* name;
	bench_run_fn run;
} bench_case;

// bench_main times every case of one implementation and prints CSV rows.
// It also prints a "baseline" row: the same loop with only the input reads,
// so readers can see the loop cost that is contained in every other row.
// Returns 0 on success, nonzero if a case produced no output at all.
int bench_main(const char* implementation, const bench_case* cases, size_t count, bench_drain_fn drain);

// bench_csv_header prints the column names that match bench_main's rows.
void bench_csv_header(void);

#ifdef __cplusplus
}
#endif

#endif // BENCH_H_
