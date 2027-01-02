// SPDX-License-Identifier: MIT

// Profile trice-fast: the controlled best case. No protection check, no cycle
// counter, no critical section, no diagnostics and no timestamps. Records go
// into a double buffer; draining happens outside the timed region.
#ifndef TRICE_CONFIG_H_
#define TRICE_CONFIG_H_

#define BENCH_TRICE_STAMP 0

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

#define TRICE_PROTECT 0
#define TRICE_DIAGNOSTICS 0
#define TRICE_CYCLE_COUNTER 0
#define TRICE_ENTER_CRITICAL_SECTION {
#define TRICE_LEAVE_CRITICAL_SECTION }

#endif // TRICE_CONFIG_H_
