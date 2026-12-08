# Build, run, and reproduce results

Use the current repository revision for new runs and record the commit with `git rev-parse HEAD`. The [evidence index](../evidence/README.md) links earlier measurements and their original revisions.

## Windows and Linux

| Requirement | Linux | Windows |
| --- | --- | --- |
| C compiler | GCC or Clang | MSVC x64 from Visual Studio 2022 Build Tools |
| Build support | CMake 3.20+ | CMake 3.21+ for the Visual Studio 2022 generator |
| FreeRTOS port | GCC POSIX | Windows MSVC/MinGW port, with a multicore host |
| Trace times | Nominal 1,000 ticks per second | Nominal 1,000 ticks per second |

Run `cmake -P cmake/test.cmake` from the source directory. It builds and tests in `build`. Add `-DBUILD_DIR="path to build"` before `-P` to use a different output directory. The [bundled kernel](../third_party/README.md) builds offline. To use a separate V11.1.0 checkout, configure directly with `cmake -S . -B build -DFREERTOS_KERNEL_PATH=/path/to/FreeRTOS-Kernel`.

Windows builds place executables in `build/Release`. Replace the `./build/<program>` paths below with the corresponding PowerShell path, for example `.\build\Release\spacecraft_tools.exe`. The [macOS guide](MACOS_SETUP.md) covers tools-only builds and Linux guests.

## Run and validate a mission

```sh
mkdir -p results/smoke
./build/spacecraft_sim --duration 9 --policy dynamic --run-id smoke01 --events results/smoke/events.csv 2> results/smoke/diagnostics.txt
./build/spacecraft_tools validate results/smoke/events.csv results/smoke/diagnostics.txt --duration 9
./build/spacecraft_tools analyze results/smoke/events.csv results/smoke/summary.csv
```

The simulator writes CSV to stdout by default. `--events` writes it directly to a file, which is useful in shells that transform redirected text. Diagnostics and the final `COUNTS` record go to stderr. Use `--help` to see the supported ranges.

The `spacecraft_sim` and compatibility target `spacecraft_sim_modular` use the same C runtime. The [source used for the earlier assessment](https://github.com/sunnatbek06/FreeRTOSproject/tree/1abe724835a4779390df2b0b9cc7e73e281a413e) is available for historical reproduction.

## Experiment sets

```sh
./build/spacecraft_tools matrix --duration 60 --repetitions 3 --output results/full
./build/spacecraft_tools contention --repetitions 3 --output results/contention
./build/spacecraft_tools review . results/review
```

The matrix executes E1–E9, saves raw logs and diagnostics, and writes a CSV manifest and summary. The contention suite runs six 15-second scenarios and saves a JSON manifest. Its first five cases request 40,000 microseconds of thread CPU time per command. Case C6 requests 20,000. In orbit insertion, telemetry processing requests twice the usual CPU time. Scenario settings and original comparisons are in the [experiment protocol](EXPERIMENTS.md).

The review tool uses the CMake executable from the build to extract only expected flat filenames from five archived ZIPs and hash those original archives. It rebuilds validation records and run, phase and pooled summaries in the selected output directory.

## Read the measurements

- Accepted and processed counts should agree when all queues drain. Counts labeled processed include messages that missed their deadlines.
- A drop means the queue rejected an attempted enqueue. A logger loss means the evidence is incomplete and causes validation to fail.
- Phase priority-update rows place the telemetry and command priorities in the latency and deadline columns. They do not contribute latency samples.
- Windows and Linux use different host scheduling and CPU-time clocks. CPU time is requested work, while reported latency is measured with the FreeRTOS tick. Compare policies within the same host and workload.
- Queue depth is sampled. Producer scheduling can change offered traffic under CPU load. A zero-tick latency falls below the tick resolution.

The [investor demo guide](INVESTOR_DEMO.md) covers the shorter demonstration and the generated browser dashboard.
