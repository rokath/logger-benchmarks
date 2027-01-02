# logger-benchmarks

Reproducible benchmarks of printf-style and deferred-formatting loggers on PC and MCUs.

**Status:** first native slice: Trice (`trice-fast`, `trice-typical`), system `snprintf` and nanoprintf on the PC.

## Run

Needs curl, unzip, CMake 3.16+ and a C compiler.

```sh
./scripts/run_all.sh
```

The script downloads the pinned inputs from [deps.lock](deps.lock), builds one program per implementation, checks that every Trice capture decodes completely, and writes `results/results.csv`: one row per implementation and case, with min/median/max nanoseconds per call and bytes per event. The `baseline` row is the empty loop that every case contains.

## What is measured

Metric            | Meaning
----------------- | -------------------------------------------------------------------------------
Time per call     | Minimum, median and maximum for one log call into a RAM buffer, without output.
CPU cycles        | Where the platform allows reading a cycle counter.
Code and RAM size | Growth compared with an empty program.
Bytes per event   | Size of the record before and on the transport.

## Candidates

- printf libraries: system `snprintf`, newlib/newlib-nano, picolibc, nanoprintf, eyalroz/printf, stb_sprintf
- Deferred formatting on MCUs: Trice, Pigweed `pw_tokenizer`, Postform, RTEdbg, defmt (later)
- Deferred loggers for PCs: NanoLog, fmtlog, Quill, Binlog

Stage 1 runs on the PC (Linux, macOS, Windows). Stage 2 runs on an STM32G0B1 board.

## Principles

- Compare equivalent information, not merely equivalent function-call syntax.
- Time only the log call; keep transport and host decoding out of the timed region.
- Report best case and realistic configurations separately.
- Pin every library version; commit no guessed numbers.

Details: [docs/plan.md](docs/plan.md)
