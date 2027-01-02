// SPDX-License-Identifier: MIT

// Native timing harness: wall-clock time per log call, min/median/max over
// many batches. Only the log calls are inside the timed region; draining the
// buffer and all printing happen between batches.
#include "bench.h"

#include <stdio.h>
#include <stdlib.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <time.h>
#endif

// Batch geometry. One batch must fit into the smallest implementation buffer
// (see the Trice configurations), and many batches give a stable median.
enum {
	BENCH_CALLS_PER_BATCH = 1024,
	BENCH_WARMUP_BATCHES = 20,
	BENCH_BATCHES = 201
};

volatile int32_t bench_values[BENCH_VALUE_COUNT];
const char* volatile bench_s = "pump A";

// bench_now_ns returns a monotonic timestamp in nanoseconds. macOS uses the
// raw uptime clock (24 MHz on Apple Silicon, about 42 ns resolution), which is
// why the harness times whole batches instead of single calls.
static uint64_t bench_now_ns(void) {
#if defined(_WIN32)
	static LARGE_INTEGER frequency; // Constant after the first call.
	LARGE_INTEGER now;
	if (frequency.QuadPart == 0) {
		QueryPerformanceFrequency(&frequency);
	}
	QueryPerformanceCounter(&now);
	return (uint64_t)((double)now.QuadPart * 1e9 / (double)frequency.QuadPart);
#elif defined(__APPLE__)
	return clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
#else
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
#endif
}

// Stringify helpers for compiler version macros.
#define BENCH_STR2(x) #x
#define BENCH_STR(x) BENCH_STR2(x)

// bench_compiler names the compiler that built this binary, for the CSV.
static const char* bench_compiler(void) {
#if defined(__clang__)
	return "clang " BENCH_STR(__clang_major__) "." BENCH_STR(__clang_minor__) "." BENCH_STR(__clang_patchlevel__);
#elif defined(__GNUC__)
	return "gcc " BENCH_STR(__GNUC__) "." BENCH_STR(__GNUC_MINOR__) "." BENCH_STR(__GNUC_PATCHLEVEL__);
#elif defined(_MSC_VER)
	return "msvc " BENCH_STR(_MSC_VER);
#else
	return "unknown";
#endif
}

// bench_target names the host OS and CPU; native runs measure the host itself.
static const char* bench_target(void) {
#if defined(_WIN32) && (defined(_M_ARM64) || defined(__aarch64__))
	return "native-windows-arm64";
#elif defined(_WIN32)
	return "native-windows-amd64";
#elif defined(__APPLE__) && defined(__aarch64__)
	return "native-macos-arm64";
#elif defined(__APPLE__)
	return "native-macos-amd64";
#elif defined(__linux__) && defined(__aarch64__)
	return "native-linux-arm64";
#elif defined(__linux__)
	return "native-linux-amd64";
#else
	return "native-unknown";
#endif
}

// bench_fill_values fills the inputs with a fixed linear congruential sequence,
// so every run and every implementation sees the same values. The shift mixes
// small and large magnitudes, and bit 0 chooses the sign.
static void bench_fill_values(void) {
	uint32_t state = 12345u;
	for (unsigned i = 0; i < BENCH_VALUE_COUNT; ++i) {
		state = state * 1664525u + 1013904223u;
		int32_t magnitude = (int32_t)((state >> 1) >> ((state >> 8) % 31u));
		bench_values[i] = (state & 1u) ? -magnitude : magnitude;
	}
}

// bench_baseline reads one input per iteration and does nothing else. Its row
// shows the loop and input-read cost that every measured case also contains.
static volatile int32_t bench_sink; // Keeps the baseline reads observable.
static void bench_baseline(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
		bench_sink = BENCH_X(i);
	}
}

// bench_no_drain is used for the baseline, which produces no bytes.
static void bench_no_drain(size_t* record_bytes, size_t* transport_bytes) {
	*record_bytes = 0;
	*transport_bytes = 0;
}

// bench_compare_double orders per-call times for the median.
static int bench_compare_double(const void* a, const void* b) {
	double x = *(const double*)a;
	double y = *(const double*)b;
	return (x > y) - (x < y);
}

// bench_one times one case and prints its row. It returns the total transport
// bytes so the caller can reject a case that silently produced nothing.
static size_t bench_one(const char* implementation, const char* name, bench_run_fn run, bench_drain_fn drain) {
	static double per_call_ns[BENCH_BATCHES]; // Static: no large stack frame.
	size_t record_total = 0;
	size_t transport_total = 0;
	size_t record_bytes;
	size_t transport_bytes;

	// Warm caches and branch predictors; results of these batches are dropped.
	for (unsigned b = 0; b < BENCH_WARMUP_BATCHES; ++b) {
		run(BENCH_CALLS_PER_BATCH);
		drain(&record_bytes, &transport_bytes);
	}
	for (unsigned b = 0; b < BENCH_BATCHES; ++b) {
		uint64_t start = bench_now_ns();
		run(BENCH_CALLS_PER_BATCH);
		uint64_t stop = bench_now_ns();
		drain(&record_bytes, &transport_bytes);
		per_call_ns[b] = (double)(stop - start) / BENCH_CALLS_PER_BATCH;
		record_total += record_bytes;
		transport_total += transport_bytes;
	}
	qsort(per_call_ns, BENCH_BATCHES, sizeof per_call_ns[0], bench_compare_double);

	double calls = (double)BENCH_BATCHES * BENCH_CALLS_PER_BATCH;
	printf("%s,%s,%s,%s,%u,%.2f,%.2f,%.2f,%.2f,%.2f\n",
	       implementation, bench_target(), bench_compiler(), name,
	       (unsigned)BENCH_CALLS_PER_BATCH,
	       per_call_ns[0], per_call_ns[BENCH_BATCHES / 2], per_call_ns[BENCH_BATCHES - 1],
	       (double)record_total / calls, (double)transport_total / calls);
	return transport_total;
}

void bench_csv_header(void) {
	printf("implementation,target,compiler,case,calls_per_batch,min_ns,median_ns,max_ns,record_bytes,transport_bytes\n");
}

int bench_main(const char* implementation, const bench_case* cases, size_t count, bench_drain_fn drain) {
	int failed = 0;
	bench_fill_values();
	bench_one(implementation, "baseline", bench_baseline, bench_no_drain);
	for (size_t i = 0; i < count; ++i) {
		if (bench_one(implementation, cases[i].name, cases[i].run, drain) == 0) {
			fprintf(stderr, "ERROR: %s case %s produced no output bytes\n", implementation, cases[i].name);
			failed = 1;
		}
	}
	return failed;
}
