// SPDX-License-Identifier: MIT

// A minimal spin lock for the "typical" Trice profile on a PC. On an MCU the
// critical section would mask interrupts; a PC program with several logging
// threads needs an atomic exchange instead, which this lock models.
#ifndef BENCH_LOCK_H_
#define BENCH_LOCK_H_

#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
// 0 = free, 1 = held. MSVC interlocked intrinsics act as full barriers.
static volatile long bench_lock_word;
static __inline void bench_lock(void) {
	while (_InterlockedExchange(&bench_lock_word, 1) != 0) {
	}
}
static __inline void bench_unlock(void) {
	_InterlockedExchange(&bench_lock_word, 0);
}
#else
// 0 = free, 1 = held. Acquire/release ordering keeps record writes inside.
static int bench_lock_word;
static inline void bench_lock(void) {
	while (__atomic_exchange_n(&bench_lock_word, 1, __ATOMIC_ACQUIRE) != 0) {
	}
}
static inline void bench_unlock(void) {
	__atomic_store_n(&bench_lock_word, 0, __ATOMIC_RELEASE);
}
#endif

#endif // BENCH_LOCK_H_
