# finalProject
# FreeRTOS spacecraft communications simulator

Run a synthetic spacecraft mission through launch, ascent, and orbit insertion. FreeRTOS schedules telemetry, ground commands, and emergency messages. The C tools run experiments and verify the recorded results.

## Download and test

1. Download the [source ZIP](https://github.com/sunnatbek06/OS_finalProject/archive/refs/heads/main.zip) and extract it.
2. Install **CMake 3.20+ on Linux** or **CMake 3.21+ on Windows**, plus a C compiler. On Ubuntu or Debian, run `sudo apt install build-essential cmake`. On Windows, install **Visual Studio 2022 Build Tools** with the **Desktop development with C++** workload and make sure `cmake` is available in PowerShell.
3. Open a terminal in the extracted folder and run:

```
cmake -P cmake/test.cmake
```

The command builds the simulator and runs the native checks. The Windows suite also runs the simulator and evidence tools from Korean-language folder names. The ZIP includes FreeRTOS, so configure, build, and test work offline once the tools are installed. Each test suite has its own folder. [Linux tests](tests/linux) · [Windows tests](tests/windows) · [GitHub Actions](https://github.com/sunnatbek06/OS_finalProject/actions/workflows/modular.yml)

## Run the demo

| Linux | Windows PowerShell |
| --- | --- |
| `./build/spacecraft_tools demo` | `.\build\Release\spacecraft_tools.exe demo` |

Open `results/demo/index.html` in a browser to compare two fresh missions with dynamic and static priorities. The dashboard includes the event logs and final counts. The [latest successful build](https://github.com/sunnatbek06/OS_finalProject/actions/workflows/modular.yml?query=branch%3Amain+is%3Asuccess) provides prebuilt x64 executables, the recorded demo, and the native test and trial results.

## Export presentation evidence

```
cmake -DPRESENTATION_RUNS=6 -P cmake/test.cmake
```

Open `build/presentation/summary.md` after the tests and trials finish. It links the CTest logs, per-run metrics, and raw CSVs and diagnostics. This command runs six trials per policy on the same host. The policy run first alternates between trials under the same workload settings.

## Project reference

- [Implementation and test guide](docs/IMPLEMENTATION_GUIDE.md)
- [Simulator architecture](docs/ARCHITECTURE.md)
- [Experiment protocol and historical results](evidence/README.md)
- [Investor demo instructions](docs/INVESTOR_DEMO.md)
- [Team contributions](docs/CONTRIBUTIONS.md)
