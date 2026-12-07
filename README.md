# FreeRTOS spacecraft communications simulator

Run a spacecraft mission with synthetic telemetry, ground commands, and emergency traffic. The host simulator runs real FreeRTOS tasks and queues. The simulator, experiment runner, trace analyzer, validator, and tests are written in C.

## Run the investor demo

Build on [Linux or Windows](docs/IMPLEMENTATION_GUIDE.md), then run one of these commands from the project root.

| Linux | Windows PowerShell |
| --- | --- |
| `./build/spacecraft_tools demo` | `.\build\Release\spacecraft_tools.exe demo` |

Open `results/demo/index.html` in a browser. It shows phase changes, simulated queues, deadline performance, and raw evidence from two fresh runs using dynamic and static scheduling. The output also works offline. See the [presentation guide](docs/INVESTOR_DEMO.md).

For an already-built package, download the artifact for your OS from the [Native C simulator workflow](https://github.com/sunnatbek06/FreeRTOSproject/actions/workflows/modular.yml) and open `demo/index.html`. The package also contains both executables for rerunning the demonstration.

## Build and test

### Linux

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### Windows

Use Visual Studio 2022 Build Tools with **Desktop development with C++** installed. The project compiles as C with the MSVC toolchain.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

CMake requires version 3.20 or newer. The first configuration fetches FreeRTOS-Kernel V11.1.0. For an offline build, add `-DFREERTOS_KERNEL_PATH=/path/to/FreeRTOS-Kernel` and use a local copy of that release. Linux and Windows tests live in [tests/linux](tests/linux) and [tests/windows](tests/windows). [macOS setup](docs/MACOS_SETUP.md) covers native evidence tools and using a Linux guest for the scheduler.

## Evidence and experiments

```sh
./build/spacecraft_tools matrix --duration 60 --repetitions 3 --output results/full
./build/spacecraft_tools contention --repetitions 3 --output results/contention
./build/spacecraft_tools review . results/review
```

The first two commands generate fresh traces. The third reviews 72 preserved Linux traces and rebuilds the phase, run and pooled tables under `results/review`. The [experiment protocol](docs/EXPERIMENTS.md), [original assessment package](deliverables/DELIVERABLES.md), and [historical verification](evidence/modular/VERIFICATION.md) preserve their original evidence.

A host tick is a nominal one-millisecond measurement interval. Queue peaks are sampled, deadlines apply to synthetic messages, and emergency latency starts when the simulator releases a fault. Results describe the runs and hosts that produced them. [Implementation guide](docs/IMPLEMENTATION_GUIDE.md).

## Team

| Member | Student ID |
| --- | --- |
| Esonov Sunnatbek Saydulla Ugli | 202412372 |
| Singla Vaidant | 202608452 |
| Rajbhandari Kusum | 202512310 |

[Project workspace](https://app.notion.com/p/4188c3a60ac581cb90f6cc8691c96392) · [Contribution record](docs/CONTRIBUTIONS.md)
