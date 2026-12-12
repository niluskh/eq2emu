# C++ static analysis

Use the Linux build dependencies listed in the [build guide](../README.md),
Python 3.9 or newer and Clang-Tidy with its matching Clang resource headers.
Run from the checkout root, inside Ubuntu when working with WSL.

## Pull request checks

For pull requests targeting `develop`, open **Checks → Static analysis**
and follow the run link. The job summary groups compiler and Clang-Tidy
findings by check, severity and component. Download the `static-analysis-debug` or
`static-analysis-release` artifact within 14 days for the Markdown reports, tool versions, build
log and per-file analysis log. If a step fails, check its output and
any available reports. Warnings are advisory. A build error, failed tool
or incomplete analysis fails the job.

The [workflow](../.github/workflows/static-analysis.yml) builds `Login`
and `WorldServer` on Ubuntu 24.04 with both Ninja presets, native CPU
tuning disabled and Recast Navigation v1.6.0. Each job builds [offline tests](../tests/README.md)
with pinned Catch2 3.8.1 and archives CTest output. A missing test suite
or failing test fails the job. Debug also uses Clang-Tidy 18 with
the root checks, including the Clang Static Analyzer dead-store check.
To reproduce the job, use its dependency list and commands in a fresh
checkout with Recast at `build/recastnavigation`, `TIDY=clang-tidy-18`,
`LC_ALL=C` and `JOBS=3`. The commands below cover local WSL builds.

A future new-warning check could compare normalized diagnostics from
the PR and its base with identical compiler, dependency versions,
flags, file scope and checks. Match stable source context across line
moves and reject partial reports before comparing. The historical
baseline and raw counts cannot reliably identify a regression.

## Reproduce the Debug baseline

Use a fresh build directory for the compiler log. Incremental builds report
only the files they recompile. The commands below match the CLion WSL
Debug profile. Both Makefiles and Ninja generate `compile_commands.json`.

```bash
build=cmake-build-wsl-debug
cmake -S . -B "$build" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build "$build" --target Login WorldServer -j3 >"$build/build.log" 2>&1
python3 tools/clang-tidy.py --compiler-log "$build/build.log"
clang-tidy-21 -p "$build" --verify-config source/LoginServer/net.cpp
python3 tools/clang-tidy.py "$build" --tool clang-tidy-21 -j4 \
  >"$build/baseline.md" 2>"$build/analysis.log"
```

Check the build exit status before counting compiler warnings. Use English
diagnostics without terminal color. For the Ninja Debug preset, configure
with `cmake --preset debug` and use `build/debug` as the build directory.
Choose a lower job count if memory is limited. The script accepts a full
path via `--tool` and defaults to `clang-tidy` on PATH.

Read the Markdown report even when Clang-Tidy exits with an error. The
runner returns 1 for incomplete analysis, lists affected files and keeps
their diagnostics. Inspect the log for details. To recheck one file, run
`clang-tidy-21 -p "$build" source/WorldServer/Entity.cpp`. Review findings
individually before changing code.

## Coverage and interpretation

The root configuration selects C++17 checks for null pointer literals,
overrides, range-loop copies, redundant control flow and Clang Static
Analyzer dead stores. The GCC build supplies a separate warning inventory.
For optional CLion inspections, select the Ubuntu toolchain, load the
CMake project, enable the project .clang-tidy configuration and run
**Inspect Code** on the same first-party directories. IDE profiles vary,
so keep IDE counts separate.

The runner selects compilation database entries in `source/LoginServer`,
`source/WorldServer` and `source/common`. Clang-Tidy processes each matching
command, including the LOGIN and WORLD variants of common sources.
Headers are covered through their includers. Counts follow the diagnostic
file's directory. Generated build trees, dependencies and the bundled
`common/xmlParser`, `common/string_util` and `WorldServer/Zone/raycast_mesh`
sources and headers are excluded.
Keep this list current when importing code.

Each table counts a diagnostic once per resolved path, line, column,
severity, message and check. Notes are excluded. Repeated header findings
collapse across targets. A missing warning option appears as
`unclassified`. Counts vary by tool version, dependencies and build flags.
A zero count can also mean the check emitted nothing for a partial run.

The current scope covers 120 distinct source files. The initial baseline
included the bundled raycast implementation and had incomplete results.
For a meaningful comparison, rerun both revisions with the same runner,
toolchain, flags, checks and exclusions. Counts from separate focused
checks cannot be added to calculate a reduction from the initial baseline.

## Initial baseline

Recorded on `a634d17` with Ubuntu WSL, CMake 4.2.3, GNU Make, GCC 15.2.0
and Ubuntu LLVM 21.1.8. The Debug database contains 153 commands for
123 distinct C++ files. Two bundled implementations are excluded.
The only tracked C++ file outside that database is an empty class wrapper.
It produced no diagnostics when checked separately with
`clang-tidy-21 source/LoginServer/Character.cpp -- -std=gnu++17 -DLOGIN -DEQ2`.

### Clang-Tidy and Clang Static Analyzer

| Check | Severity | LoginServer | WorldServer | common |
| --- | --- | ---: | ---: | ---: |
| clang-analyzer-deadcode.DeadStores | warning | 3 | 161 | 12 |
| clang-diagnostic-error | error | 0 | 1 | 1 |
| clang-diagnostic-non-pod-varargs | error | 0 | 11 | 0 |
| modernize-use-nullptr | warning | 89 | 1861 | 365 |
| modernize-use-override | warning | 0 | 118 | 21 |
| readability-redundant-control-flow | warning | 2 | 6 | 3 |

121 source files attempted, 2654 distinct diagnostics.

Partial results. Clang-Tidy failed on 5 files.

- `source/WorldServer/Bots/BotCommands.cpp`
- `source/WorldServer/Commands/Commands.cpp`
- `source/WorldServer/Entity.cpp`
- `source/WorldServer/client.cpp`
- `source/common/MiscFunctions.cpp`

Clang rejected non-POD variadic arguments, a capture of a variable with
non-automatic storage duration and a mismatched exception specification
for `strlcpy`. These 13 errors limit coverage in the five files above.
The other 2,641 findings are warnings. The range-copy check emitted none.
This baseline records existing diagnostics for later triage. No fixes
were applied and no CLion-only inspection results are included.

### GCC Debug build

| Check | Severity | LoginServer | WorldServer | common |
| --- | --- | ---: | ---: | ---: |
| -Waddress | warning | 0 | 1 | 4 |
| -Wcast-qual | warning | 10 | 0 | 10 |
| -Wdangling-else | warning | 0 | 1 | 0 |
| -Wdeprecated-declarations | warning | 0 | 1 | 0 |
| -Wformat-overflow= | warning | 0 | 3 | 4 |
| -Wformat-truncation= | warning | 0 | 5 | 0 |
| -Wformat= | warning | 0 | 7 | 0 |
| -Winfinite-recursion | warning | 0 | 2 | 0 |
| -Wmaybe-uninitialized | warning | 0 | 3 | 2 |
| -Wmisleading-indentation | warning | 0 | 9 | 0 |
| -Wnonnull-compare | warning | 0 | 0 | 1 |
| -Woverloaded-virtual= | warning | 0 | 4 | 0 |
| -Wparentheses | warning | 1 | 13 | 0 |
| -Wreorder | warning | 0 | 0 | 5 |
| -Wsequence-point | warning | 0 | 1 | 0 |
| -Wsign-compare | warning | 3 | 67 | 7 |
| -Wstringop-overread | warning | 0 | 0 | 1 |
| -Wstringop-truncation | warning | 0 | 6 | 0 |
| -Wswitch | warning | 0 | 11 | 0 |
| -Wunused-but-set-variable | warning | 1 | 39 | 1 |
| -Wunused-function | warning | 0 | 0 | 2 |
| -Wunused-result | warning | 0 | 38 | 0 |
| -Wunused-value | warning | 0 | 3 | 0 |
| -Wunused-variable | warning | 4 | 175 | 6 |
| -Wwrite-strings | warning | 69 | 49 | 0 |
| unclassified | warning | 0 | 1 | 0 |

570 distinct diagnostics.
