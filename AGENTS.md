# Repository Agent Rules

## Scope

- Change only what the requested task needs. Propose other improvements separately.
- Treat explicit user decisions from earlier turns as binding until the user changes them.
- If the intended result is unclear, ask before implementing.

## Benchmark integrity

- Never commit guessed or hand-edited numbers. Results come only from the scripts.
- Keep transport, file output and host decoding out of the timed region.
- Compare equivalent information. A change that favors one implementation, for example by giving it a weaker competitor or hiding a cost, must be rejected.
- A Trice result counts only if `scripts/check_trice.sh` decodes its capture cleanly.

## Third-party code

- Pin every dependency in `deps.lock` with version and SHA-256. `scripts/fetch.sh` downloads into the ignored `third_party/`.
- Vendored copies and Git submodules are not allowed. New dependencies need explicit user approval.

## Scripts and portability

- Shell scripts must run with POSIX `sh` on Linux, macOS and Windows (Git Bash), including Bash 3.2 on macOS.
- Stabilize the working directory once near the top of a script, then use relative paths.
- No absolute paths in files, scripts or build commands.
- Failure messages must name the expected file, pattern or tool.

## Code and documentation

- New `.c`, `.h` and `.sh` files start with an `SPDX-License-Identifier: MIT` line.
- Comments are in English and explain intent, invariants and side effects.
- Avoid dynamic memory allocation in benchmark code.
- Keep documentation short. Lead with the action, use small examples and compact tables.
- Format Markdown tables with aligned columns and without leading or trailing pipes.

## Git

- `git commit` and `git push` need an explicit user instruction.
- A plain "commit" request means: reply only with copyable `git add -- <explicit paths> && git commit -m "<English message>"` commands, grouped by topic.
- Commit messages are in English.
- Leave `build/`, `third_party/` and local result files out of commits unless the user asks for them.
