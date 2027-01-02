// SPDX-License-Identifier: MIT

// Profile trice-typical: production-style settings. Buffer overflow protection,
// cycle counter, library diagnostics (default), a real critical section and a
// 32-bit timestamp on every record.
#ifndef TRICE_CONFIG_H_
#define TRICE_CONFIG_H_

#include <stdint.h>

#include "bench_lock.h"

#define BENCH_TRICE_STAMP 1
// Defined in cases_trice.c; reading it costs one load, like a timer register.
extern volatile uint32_t bench_stamp32;
#define TriceStamp16 ((uint16_t)bench_stamp32)
#define TriceStamp32 bench_stamp32

#define TRICE_BUFFER TRICE_DOUBLE_BUFFER
// Each half holds one benchmark batch (1024 records) with ample margin.
#define TRICE_DEFERRED_BUFFER_SIZE 65536
// Trice TCOBS-encodes a whole half buffer in place, writing the output from
// TRICE_DATA_OFFSET bytes before the data. Nearly incompressible data grows by
// about 1/31 (3 %), so a 20 KB batch needs about 700 bytes of headroom. The
// default of 64 silently corrupts such long packets; 2048 leaves margin.
#define TRICE_DATA_OFFSET 2048
#define TRICE_DEFERRED_OUTPUT 1
#define TRICE_DEFERRED_AUXILIARY8 1

#define TRICE_PROTECT 1
#define TRICE_CYCLE_COUNTER 1
#define TRICE_ENTER_CRITICAL_SECTION \
	{                                \
		bench_lock();
#define TRICE_LEAVE_CRITICAL_SECTION \
	bench_unlock();                  \
	}

#endif // TRICE_CONFIG_H_
