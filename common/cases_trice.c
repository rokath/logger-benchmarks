// SPDX-License-Identifier: MIT

// Trice cases. The same source builds every Trice profile; the profile's
// triceConfig.h decides protection, cycle counter, critical section and
// whether the calls carry a 32-bit timestamp (BENCH_TRICE_STAMP).
// 'trice bind' adds the sidecar include below and assigns the IDs.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bench.h"
#include "trice.h"
#include "trice_sidecar_cases_trice_c_7BD04A5C8694957D.h" // trice-bind: keep as last include before this file's Trice calls

#ifndef BENCH_IMPL_NAME
#error "BENCH_IMPL_NAME must name the Trice profile, for example trice-fast"
#endif

// The double buffer's write pointers are library globals without a public
// declaration; the drain reads them to report the record size in RAM.
extern uint32_t* TriceBufferWritePositionStart;

// Transport bytes of the current batch, summed by the deferred output writer.
static size_t bench_transport_bytes;

// Optional capture of the whole transport stream, opened when the environment
// variable BENCH_CAPTURE names a file. scripts/check_trice.sh decodes it with
// the trice tool to prove that every timed record is complete and readable.
static FILE* bench_capture;

// bench_count_transport stands in for a UART: it counts the framed bytes and
// copies them to the capture file if one is open. It runs inside
// TriceTransfer, which the harness calls only outside the timed region.
static void bench_count_transport(const uint8_t* enc, size_t len) {
	bench_transport_bytes += len;
	if (bench_capture != NULL && fwrite(enc, 1u, len, bench_capture) != len) {
		fprintf(stderr, "ERROR: writing the BENCH_CAPTURE file failed\n");
		exit(1);
	}
}

#if BENCH_TRICE_STAMP
// A plain counter models a free-running hardware timer register: reading it
// costs one load, like TIM2->CNT on an MCU. It is incremented between batches.
volatile uint32_t bench_stamp32;
#endif

// Each case function logs `calls` times with live inputs. Both spellings exist
// so that one source serves profiles with and without timestamps.
static void case_const(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
#if BENCH_TRICE_STAMP
		TRice("constant\n");
#else
		trice("constant\n");
#endif
	}
}

static void case_value(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
#if BENCH_TRICE_STAMP
		TRice("value=%d\n", BENCH_X(i));
#else
		trice("value=%d\n", BENCH_X(i));
#endif
	}
}

static void case_hex(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
#if BENCH_TRICE_STAMP
		TRice("hex=%08x\n", BENCH_X(i));
#else
		trice("hex=%08x\n", BENCH_X(i));
#endif
	}
}

static void case_two(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
#if BENCH_TRICE_STAMP
		TRice("x=%d y=%d\n", BENCH_X(i), BENCH_Y(i));
#else
		trice("x=%d y=%d\n", BENCH_X(i), BENCH_Y(i));
#endif
	}
}

static void case_three(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
#if BENCH_TRICE_STAMP
		TRice("x=%d y=%d z=%d\n", BENCH_X(i), BENCH_Y(i), BENCH_Z(i));
#else
		trice("x=%d y=%d z=%d\n", BENCH_X(i), BENCH_Y(i), BENCH_Z(i));
#endif
	}
}

// Runtime strings are copied into the record; the host formats them later.
static void case_text(unsigned calls) {
	for (unsigned i = 0; i < calls; ++i) {
#if BENCH_TRICE_STAMP
		TRiceS("text=%s\n", bench_s);
#else
		triceS("text=%s\n", bench_s);
#endif
	}
}

// bench_trice_drain measures the filled half buffer, then lets Trice frame and
// "send" it. With no slow device attached, one TriceTransfer empties it.
static void bench_trice_drain(size_t* record_bytes, size_t* transport_bytes) {
	*record_bytes = (size_t)(TriceBufferWritePosition - TriceBufferWritePositionStart) * sizeof(uint32_t);
	bench_transport_bytes = 0;
	TriceTransfer();
	*transport_bytes = bench_transport_bytes;
#if BENCH_TRICE_STAMP
	bench_stamp32 += 1000u;
#endif
}

// The case names match cases_printf.c so rows can be compared directly.
static const bench_case bench_trice_cases[] = {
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
	const char* capture = getenv("BENCH_CAPTURE");
	if (capture != NULL && (bench_capture = fopen(capture, "wb")) == NULL) {
		perror(capture);
		return 1;
	}
	UserNonBlockingDeferredWrite8AuxiliaryFn = bench_count_transport;
	TriceInit();
	int result = bench_main(BENCH_IMPL_NAME, bench_trice_cases, sizeof bench_trice_cases / sizeof bench_trice_cases[0], bench_trice_drain);
	if (bench_capture != NULL && fclose(bench_capture) != 0) {
		perror(capture);
		return 1;
	}
	return result;
}
