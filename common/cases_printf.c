// SPDX-License-Identifier: MIT

// printf-style cases: format the same information into a RAM buffer.
// BENCH_NANOPRINTF selects nanoprintf; otherwise the system snprintf is used.
// No output device is involved, matching the Trice cases, whose transport is
// also outside the timed region.
#include <stdio.h>
#include <string.h>

#include "bench.h"

#ifndef BENCH_IMPL_NAME
#error "BENCH_IMPL_NAME must name the printf implementation, for example nanoprintf"
#endif

#if BENCH_NANOPRINTF
// nanoprintf with its default feature set (field width, precision, float).
#define NANOPRINTF_IMPLEMENTATION
#include "nanoprintf.h"
#define BENCH_SNPRINTF npf_snprintf
#else
#define BENCH_SNPRINTF snprintf
#endif

// The formatted text of the last call. It is a global, so the formatting
// cannot be optimized away even when the formatter is inlined.
char bench_text[64];

// Bytes formatted in the current batch, without the terminating NUL.
static size_t bench_text_bytes;

// bench_add records one result; a negative return would be a formatter error.
static void bench_add(int n) {
	if (n > 0) {
		bench_text_bytes += (size_t)n;
	}
}

// The cases mirror cases_trice.c one to one, including the trailing newline.
static void case_const(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
		bench_add(BENCH_SNPRINTF(bench_text, sizeof bench_text, "constant\n"));
	}
}

static void case_value(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
		bench_add(BENCH_SNPRINTF(bench_text, sizeof bench_text, "value=%d\n", (int)BENCH_X(i)));
	}
}

static void case_hex(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
		bench_add(BENCH_SNPRINTF(bench_text, sizeof bench_text, "hex=%08x\n", (unsigned)BENCH_X(i)));
	}
}

static void case_two(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
		bench_add(BENCH_SNPRINTF(bench_text, sizeof bench_text, "x=%d y=%d\n", (int)BENCH_X(i), (int)BENCH_Y(i)));
	}
}

static void case_three(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
		bench_add(BENCH_SNPRINTF(bench_text, sizeof bench_text, "x=%d y=%d z=%d\n", (int)BENCH_X(i), (int)BENCH_Y(i), (int)BENCH_Z(i)));
	}
}

static void case_text(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
		bench_add(BENCH_SNPRINTF(bench_text, sizeof bench_text, "text=%s\n", bench_s));
	}
}

// For text output, the formatted bytes are both the record and what a UART
// would carry, so both columns get the same value.
static void bench_printf_drain(size_t* record_bytes, size_t* transport_bytes) {
	*record_bytes = bench_text_bytes;
	*transport_bytes = bench_text_bytes;
	bench_text_bytes = 0;
}

static const bench_case bench_printf_cases[] = {
    {"const", case_const},
    {"value", case_value},
    {"hex", case_hex},
    {"two", case_two},
    {"three", case_three},
    {"text", case_text},
};

int main(int argc, char** argv) {
	// "--header" prints the CSV column names, so scripts need not repeat them.
	if (argc > 1 && strcmp(argv[1], "--header") == 0) {
		bench_csv_header();
		return 0;
	}
	return bench_main(BENCH_IMPL_NAME, bench_printf_cases, sizeof bench_printf_cases / sizeof bench_printf_cases[0], bench_printf_drain);
}
