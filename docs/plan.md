# Plan: Reproducible logger benchmarks

Status: first native slice runs (Trice fast/typical, system `snprintf`, nanoprintf). Origin: benchmark handover in the [Trice](https://github.com/rokath/trice) repository, moved here on 2027-01-01.

## Goal

Build a permanent, reproducible benchmark project that lets users compare Trice with several `printf`-like implementations and other deferred-formatting loggers, run the tests themselves, change the configuration, and reproduce the results on different targets.

## Decisions (2027-01-01)

Topic            | Decision
---------------- | --------------------------------------------------------------------------------------------------------------------------------------------
Repository       | This separate repository, not a folder in the Trice repository. Trice links here, for example from its `docs/rm/performance.md`.
Trice version    | The benchmark uses a pinned Trice release tag or commit.
Third-party code | Downloaded at build time: pinned commit plus checksum into an ignored folder. No vendored copies, no submodules.
Stage 1          | Native PC (Linux, macOS, Windows).
Stage 2          | STM32G0B1 evaluation board; reuse the measurement method of Trice's `examples/G0B1_inst`.
Later            | Rust/defmt as a separate branch of work; ATmega328P; ESP32.
Metrics          | Time per call, CPU cycles where available, Flash/code and RAM size deltas.
Mac cycles       | Default: time in ns. Optional with `sudo`: real cycles via the private kperf framework, clearly labelled.
Build system     | CMake (native Linux, macOS and Windows including MSVC) instead of Make (2027-01-02).
Trice tool       | Release binary of the pinned Trice version, downloaded by `scripts/fetch.sh` for `trice bind` (2027-01-02).

The benchmark must avoid cherry-picking a slow `printf` implementation. It should compare equivalent information and make clear which work is performed on the target and which is deferred to the host.

## Core principles

- Do not make the historic 6-clock result the headline metric.
- Measure current Trice versions and current configurations.
- Treat roughly 16 clocks as a possible optimized-case expectation only until measured.
- Expect realistic Trice settings such as cycle counter, protection and critical sections to cost substantially more; a value around 100 clocks is plausible but must be measured, not assumed.
- Report best case, realistic case and on-target formatting separately.
- Compare several `printf` implementations.
- Separate record creation, formatting and transport costs.
- Prefer reproducible source, scripts and machine-readable result files over hand-maintained tables.
- Distinguish simulated cycles from measurements on real silicon.

## Suggested project layout

```text
logger-benchmarks/
    common/
        bench.c
        bench.h
        cases.c
        cases.h
        result.c
        result.h

    native/
        Makefile
        triceConfig.h

    stm32g0b1/
        ...
        triceConfig.h

    atmega328p/
        ...
        triceConfig.h

    esp32/
        ...                 # later

    third_party/            # ignored; filled by scripts/fetch.sh
        nanoprintf/
        ...

    deps.lock               # name, URL, pinned commit, checksum per dependency

    scripts/
        fetch.sh
        run_all.sh
        collect_results.py

    results/
        results.csv
        results.md
```

The common benchmark source should be shared across targets as far as practical.

## Benchmark candidates

Stage 1 (PC) includes all groups below. Licenses must be confirmed before the first download script is written.

Group              | Candidate                                        | Language | License (to confirm) | Stage 1 PC           | Stage 2 G0B1
------------------ | ------------------------------------------------ | -------- | -------------------- | -------------------- | ----------------------------
Trice              | `trice-fast`, `trice-typical`, `trice-on-target` | C        | MIT                  | yes                  | yes
printf             | System `snprintf` (glibc, macOS libc, MSVCRT)    | C        | –                    | yes                  | –
printf             | newlib / newlib-nano, picolibc                   | C        | BSD-like             | –                    | yes
printf             | nanoprintf                                       | C        | Unlicense / 0BSD     | yes                  | yes
printf             | eyalroz/printf (mpaland fork)                    | C        | MIT                  | yes                  | yes
printf             | stb_sprintf                                      | C        | Public domain / MIT  | yes                  | yes
Deferred, embedded | Pigweed `pw_tokenizer`                           | C/C++    | Apache-2.0           | yes                  | yes
Deferred, embedded | Postform                                         | C++      | to check             | check                | yes
Deferred, embedded | RTEdbg                                           | C        | to check             | check                | yes
Deferred, embedded | SEGGER SystemView host-based formatting          | C        | SEGGER terms         | –                    | optional
Deferred, embedded | Percepio TraceRecorder `xTracePrintF`            | C        | to check             | –                    | optional
Deferred, embedded | Zephyr dictionary-based logging                  | C        | Apache-2.0           | –                    | optional, includes RTOS cost
Deferred, embedded | defmt                                            | Rust     | MIT / Apache-2.0     | –                    | later, separate Rust branch
Deferred, PC only  | NanoLog (PlatformLab)                            | C++17    | ISC                  | yes, Linux/x86 first | –
Deferred, PC only  | fmtlog                                           | C++17    | MIT                  | yes                  | –
Deferred, PC only  | Quill                                            | C++17    | MIT                  | yes                  | –
Deferred, PC only  | MS Binlog                                        | C++      | Apache-2.0           | yes                  | –

Not suitable for reproducible numbers: Memfault Compact Logs (needs SDK and Memfault tooling). Unclear whether elog (martinribelotta) formats on the host.

Published latency numbers for the C++ loggers mostly come from the Quill author. Reproduce them; do not quote them as results.

Vendor libraries such as IAR or Keil can be added later if they can be tested reproducibly.

## Trice profiles

### `trice-fast`

Purpose: current optimized record-creation path.

Typical characteristics:

```text
TRICE_CYCLE_COUNTER = 0
TRICE_PROTECT = 0
critical section disabled
no diagnostics
deferred output
fast buffer configuration, probably double buffer
```

This is a controlled best-case configuration. It must be labelled as such.

### `trice-typical`

Purpose: realistic production-style instrumentation.

Typical characteristics:

```text
TRICE_CYCLE_COUNTER = 1
TRICE_PROTECT = 1
critical section enabled
realistic timestamp configuration
normal diagnostics/buffer choices as appropriate
```

This profile is more important than the absolute fastest profile.

### `trice-on-target`

Purpose: compare Trice when text formatting/decoding is performed on the target.

This is the closest architectural comparison with conventional `printf`.

## Common test cases

Use semantically equivalent outputs.

Suggested cases:

```c
EVENT("constant");
EVENT("value=%d", x);
EVENT("hex=%08x", x);
EVENT("x=%d y=%d", x, y);
EVENT("x=%d y=%d z=%d", x, y, z);
EVENT("text=%s", s);
EVENT("f=%.3f", f);      // only where float support is intentionally enabled
```

The constant/no-payload case is useful for minimum instrumentation cost, but it must not dominate the presentation of results.

## Measurements

Collect at least:

- CPU cycles per event, see "PC timing" below
- minimum / median / maximum or a documented deterministic value
- Flash delta relative to an empty/minimal program
- static RAM delta
- stack usage where practical
- bytes produced per event before transport
- bytes on the transport
- maximum sustainable event rate
- behavior inside an ISR / critical path
- compiler and optimization flags
- exact Trice configuration
- exact library versions / commits

Where useful, also measure end-to-end latency, but keep it separate from target-side instrumentation cost.

## Measurement layers

### A. Target-side work only

Compare:

```text
snprintf -> RAM buffer
Trice    -> Trice record buffer
```

No UART, RTT, USB or file I/O in the timed region.

### B. Encoded bytes / bandwidth

Record how many bytes are generated for equivalent information.

Example:

```text
printf text:  "value=12345\n"
Trice:        ID + payload + optional metadata
```

### C. End-to-end path

Measure from instrumentation call until readable host output only as a separate experiment.

Transport latency must not be mixed with the CPU-cost benchmark.

## Timing methodology

### PC timing

Platform            | Time                                        | Cycles
------------------- | ------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------
x86 Linux/Windows   | `clock_gettime` / `QueryPerformanceCounter` | `rdtsc` (reference clock); Linux also `perf_event_open` cycles
Linux ARM64         | `clock_gettime`                             | `perf_event_open` cycles
macOS Apple Silicon | `clock_gettime_nsec_np`                     | only via the private kperf framework and `sudo`; without it only the 24 MHz counter (about 42 ns resolution), so report averages over many calls

Time many repeated calls, report minimum, median and maximum, and pin the thread to one core where the OS allows it. Background threads of the C++ loggers run outside the timed region; state that in the results.

PC code and RAM size: `size` or linker map delta against an empty program. Useful only as an indication; meaningful sizes come from the G0B1 stage.

### Real STM32 hardware

For STM32G0B1, reuse the existing Trice benchmark infrastructure where possible:

- existing `G0B1_inst`
- existing `triceFast.c`
- TIM2 configured as CPU-clock-synchronous counter
- GCC and Clang builds
- compiler barriers around timing reads
- `DSB` where needed to ensure stores are complete
- repeated straight-line calls to reduce timing-reader overhead

The current G0B1 benchmark is already a good basis and should be generalized rather than replaced.

### LabWired

LabWired is useful for:

- deterministic firmware execution
- automated CI
- users without boards
- UART and other peripheral behavior
- cross-target reproducibility

But simulator cycle counts must not automatically be presented as real-silicon cycle counts.

For Cortex-M, LabWired itself documents that timing fidelity depends on the model and is not universally silicon-cycle-accurate. Therefore label results clearly:

```text
Simulated cycles
Measured hardware cycles
```

where applicable.

### ATmega328P / AVR8

This is an especially interesting second target.

LabWired currently supports an ATmega328P/Arduino Uno path and models AVR instruction timing using the AVR instruction-cycle counts rather than a generic one-instruction/one-cycle assumption.

Advantages:

- 8-bit MCU
- 16 MHz
- 32 KB Flash
- 2 KB SRAM
- avr-gcc
- UART and interrupt support
- easy real-hardware validation with Arduino Uno/Nano

A working Trice benchmark here would demonstrate that Trice is not restricted to 32-bit Cortex-M systems.

## Target priority

Recommended implementation order:

1. Native PC
2. STM32G0B1
3. ATmega328P / Arduino Uno
4. ESP32 later
5. optionally STM32H563 as a strongly LabWired-validated ARM target

### Native PC

Purpose: zero-friction entry point.

Example workflow:

```sh
git clone .../logger-benchmarks
cd logger-benchmarks
./scripts/fetch.sh
make TARGET=native
./build/native/benchmark
```

Native results are useful for experimentation but are not substitutes for MCU timing measurements.

### STM32G0B1

Best first MCU target because Trice already has:

- `G0B1_inst`
- configurable clock benchmarks
- GCC and Clang support
- TIM2-based cycle measurement
- existing real hardware

LabWired also has an STM32G0B1RE model, but it is currently a limited model slice rather than a fully silicon-validated timing reference.

### ATmega328P

Best demonstration of 8-bit portability and resource constraints.

Prefer both:

- LabWired execution for reproducibility
- optional real Uno/Nano measurement for validation

### ESP32

Add later.

LabWired supports classic ESP32/Xtensa paths, but the classic ESP32 model is currently described as structural without silicon diff. It is therefore useful for functional demonstration, but not yet the preferred source of published cycle-accurate comparison numbers.

## Result format

Generate machine-readable and human-readable outputs.

Example:

```text
implementation,target,compiler,case,cycles,flash_delta,ram_delta,stack,bytes
trice-fast,g0b1,gcc,const,17,....
trice-typical,g0b1,gcc,const,....
nanoprintf,g0b1,gcc,int,....
```

Generate `results.md` automatically from `results.csv`.

A result table might look like:

| Implementation | Target | Case | Cycles | Flash Δ | Stack | Bytes |
|---|---|---|---:|---:|---:|---:|
| Trice fast | G0B1 | integer | measured | measured | measured | measured |
| Trice typical | G0B1 | integer | measured | measured | measured | measured |
| Trice on-target | G0B1 | integer | measured | measured | measured | measured |
| nanoprintf | G0B1 | integer | measured | measured | measured | measured |
| newlib-nano | G0B1 | integer | measured | measured | measured | measured |

Do not commit guessed numbers.

## User-facing workflow

The project should encourage experimentation.

Possible interface:

```sh
make TARGET=native IMPL=trice-typical
make TARGET=g0b1 IMPL=trice-fast
make TARGET=avr IMPL=nanoprintf
```

and optionally:

```sh
./scripts/run_all.sh
```

Users should be able to:

- change the benchmark source
- switch Trice features on/off
- switch compiler
- switch `printf` implementation
- add new test cases
- rerun and regenerate the tables

## CI

CI should at least verify:

- native builds on Linux/macOS/Windows where practical
- G0B1 firmware builds
- AVR firmware builds
- LabWired tests for supported targets
- result parser/schema validity
- no stale generated result table

Real-hardware timing results should not be silently regenerated in normal CI unless a dedicated HIL runner exists.

## Fairness requirements

A benchmark change should be rejected if it:

- compares one deliberately weak `printf` implementation against Trice
- times UART or filesystem output inside one implementation but not another
- reports simulated cycles as silicon measurements without qualification
- reports only Trice's fastest configuration
- hides protection/timestamp/critical-section costs
- compares different semantic payloads
- omits compiler/version/configuration metadata

## First steps

Step                                                                                           | State
---------------------------------------------------------------------------------------------- | ----------------------------------------------------
`deps.lock` and `scripts/fetch.sh` (pinned version plus SHA-256, download into `third_party/`) | done for Trice v2.0.0 and nanoprintf v0.9.0
Common cases and native timing harness (min/median/max time per call)                          | done; cycles per platform still open
Trice profiles `trice-fast`, `trice-typical`                                                   | done; `scripts/check_trice.sh` decodes every capture
Trice profile `trice-on-target`                                                                | open
System `snprintf`, nanoprintf                                                                  | done
Confirm licenses of the remaining candidates, then add them one by one                         | open
Check whether Postform and RTEdbg build natively on the PC; check NanoLog on macOS ARM         | open
Generate `results/results.md` from `results/results.csv`                                       | open
CI: native builds and the decode check on Linux, macOS and Windows                             | open
Stage 2: port the harness to the STM32G0B1 board                                               | open

Lesson from the first slice: Trice encodes each half buffer in place. With long packets the default `TRICE_DATA_OFFSET` of 64 bytes is too small, and the damage is silent. The profiles therefore set 2048, and the decode check guards against a repeat.

## Sources

- [NanoLog](https://github.com/PlatformLab/NanoLog), [NanoLog paper, USENIX ATC 2018](https://www.usenix.org/node/216076)
- [Quill](https://github.com/odygrd/quill), [cc_log_benchmark](https://github.com/MuggleWei/cc_log_benchmark), [logger-bench](https://github.com/RafaGago/logger-bench)
- [nanoprintf](https://github.com/charlesnicholson/nanoprintf), [eyalroz/printf](https://github.com/eyalroz/printf)
- [pw_tokenizer](https://pigweed.dev/pw_tokenizer/), [Postform](https://github.com/Javier-varez/Postform), [RTEdbg](https://github.com/RTEdbg/RTEdbg)
- [SEGGER host-based formatting](https://kb.segger.com/Host-based_formatting), [defmt](https://github.com/knurling-rs/defmt)
- [Zephyr dictionary-based logging](https://docs.zephyrproject.org/latest/services/logging/index.html#dictionary-based-logging)
- [darwin-kperf](https://docs.rs/darwin-kperf), [kperf example (ibireme)](https://gist.github.com/ibireme/173517c208c7dc333ba962c1f0d67d12)
- [LabWired](https://github.com/w1ne/labwired-core), [LabWired fidelity](https://docs.labwired.com/fidelity/)

## Key statement

The project should be built around this principle:

> Compare equivalent information, not merely equivalent function-call syntax.

Trice and `printf` have different architectures. The benchmark should make those differences measurable instead of obscuring them.
