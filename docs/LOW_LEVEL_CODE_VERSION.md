# Modular low-level code version

> Historical implementation record. For the active Windows and Linux builds, shutdown protocol, and C tools, see the [current implementation guide](IMPLEMENTATION_GUIDE.md).

Review supplement — 17 November 2026.

This is a complete second implementation of the simulator, built as
`spacecraft_sim_modular`. The original `src/main.c` and `spacecraft_sim` target
remain available. The new version implements the existing low-level design in
eight C translation units and two headers. It is a modular refactor, not a new
scheduling algorithm; previous experiment results belong to the original binary.

## File and interface map

| File | Responsibility and main interfaces |
|---|---|
| `src/modular/main.c` | Entrypoint: default configuration, parse arguments, start mission |
| `src/modular/config.h` | Public `AppConfig`, `Policy`, `configDefaults`, `configParse` |
| `src/modular/config.c` | Validate all seven options, bounds and run IDs; return status to caller |
| `src/modular/app_internal.h` | Internal records, one shared `App`, task and module interfaces |
| `src/modular/runtime.c` | Own `app`; allocate four queues; create ten tasks; run scheduler; fatal hooks |
| `src/modular/producers.c` | Telemetry, ground-command and emergency sources; accepted/drop counts |
| `src/modular/workers.c` | Receive copied messages, simulate service, classify deadlines, count completion |
| `src/modular/workload.c` | Integer workload and optional measured thread CPU-time service |
| `src/modular/mission.c` | Phase transitions, four priority policies, drain and process termination |
| `src/modular/logging.c` | Nonblocking event publication, sampled queue monitor, CSV writer |
| `tests/test_modular_config.py` | Compile real parser; exercise defaults, boundaries, policies and invalid inputs |
| `.github/workflows/modular.yml` | Linux build, unit/CLI tests, four-policy and CPU-service smoke runs |

## Initialization and ownership

`main → configDefaults → configParse → appRun → vTaskStartScheduler`.
Invalid arguments return 2 before any FreeRTOS resource is created. Numeric
parsing returns errors to its caller instead of terminating the process inside
the configuration module. If any numeric argument is invalid, later duplicate
options cannot erase that error. After any parse failure the configuration is
invalid and must not be used. Duplicate valid options use the last value.

`runtime.c` defines the single `App` object; the internal header declares it.
The program supports one mission per process, not repeated `appRun` calls.
Configuration, queue handles and epoch are initialized before scheduler startup
and then stay fixed. Worker handles are created before PhaseManager starts.
Phase, stop flags and all counters are C11 atomics. FreeRTOS queues synchronize
record transfer. No additional locks are held during delays, queue receives or
CPU service. This intentionally shared internal context makes task ownership
explicit; it is not a public application API.

`Message` holds creation tick, source-local ID and creation phase. Each send
copies the whole record; a source never transfers a pointer to its stack.
`Event` holds relative tick, phase, static channel/event strings, depth, latency
and deadline. Logger owns stdout after startup. Runtime prints the header before
scheduling. MissionEnd emits final counters to stderr before host process exit.
IDs are still not exported in CSV.

## Task execution contract

| Task | Priority | Operation / pacing |
|---|---:|---|
| TelemetryWorker | policy, starts 3 | Receive with 20 ms timeout; loop work + optional service; deadline 100 ticks |
| CommandWorker | policy, starts 2 | Receive with 20 ms timeout; loop work + optional service; deadline 80 ticks |
| EmergencyWorker | 5 | Receive with 20 ms timeout; deadline 20 ticks |
| PhaseManager | 4 | Poll 10 ms; switch phase at mission thirds |
| TelemetrySource | 2 | Nonblocking send then delay 50 / 100 / 40 ms by phase |
| GroundSource | 2 | Nonblocking send then delay 160 / 60 / 100 ms by phase |
| FaultSource | 2 | Delay configured interval, recheck stop, then inject |
| QueueMonitor | 1 | Sample three input queues every 250 ms |
| Logger | 1 | Receive event with 20 ms timeout; serialize CSV |
| MissionEnd | 6 | Wait mission duration, stop/drain, print counters, exit |

Each task requests 2,048 stack units. Input capacities are configurable telemetry
(default 16), command 16, emergency 8. Event capacity is 1,024. Full input queues
increment channel drop counters and publish a drop event; a full event queue
increments `dropLog`. Loss is detected by the evidence validator.

For dynamic policy telemetry/command priorities are 3/2 in launch and orbit,
2/3 in ascent. Static is always 3/2; equal is 2/2; inverted is 1/4. Updates occur
sequentially, not as one atomic scheduler operation. Completion latency uses
unsigned tick subtraction; equality to the deadline is on time. Completion rows
carry the message's creation phase. Control priority-update rows reuse latency
and deadline columns to store priorities and must be excluded from metrics.

## Shutdown and limitations

The implementation preserves the original shutdown algorithm: stop sources;
wait the emergency interval plus 100 ticks; drain input queues for up to 1,500
ticks; stop workers and wait 200 ticks; publish `finished`; drain event queue for
up to 2,000 ticks; stop logger, wait 100 ticks, print counters, exit. Queue-empty
is not an acknowledged task join. An in-flight service may outlast these grace
periods at extreme settings. Always validate traces; exit code zero alone is
insufficient. Source pacing uses relative delays, so offered traffic can change
under contention. Ticks are not calibrated physical milliseconds. Queue depths
are observations, not exact high-water marks. This is an educational host
simulator, not flight software.

## Build and run (Linux)

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target spacecraft_sim_modular -j2
ctest --test-dir build --output-on-failure
./build/spacecraft_tools check-cli build/spacecraft_sim_modular
mkdir -p results/modular
./build/spacecraft_sim_modular --duration 9 --policy dynamic --emergency-interval 100 --run-id modular_demo > results/modular/events.csv 2> results/modular/diagnostics.txt
./build/spacecraft_tools validate results/modular/events.csv results/modular/diagnostics.txt --duration 9
./build/spacecraft_tools analyze results/modular/events.csv results/modular/summary.csv
```

All existing CLI options and the eight-column CSV schema are retained. To run
a new full experiment matrix, use a distinct output directory:

```sh
./build/spacecraft_tools matrix --executable build/spacecraft_sim_modular --duration 60 --repetitions 3 --output results/modular-matrix
```

Do not substitute original evidence for runs of this executable. The macOS
CMake guard remains in place; Linux is the supported project runtime.

## Verification record

See [modular verification](../evidence/modular/VERIFICATION.md). The original
PDF/report package remains a dated snapshot; this supplement documents the new
source version separately.
