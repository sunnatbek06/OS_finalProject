# Present the FreeRTOS spacecraft simulator

Open `demo/index.html` from your platform’s package from the [latest successful build](https://github.com/sunnatbek06/OS_finalProject/actions/workflows/modular.yml?query=branch%3Amain+is%3Asuccess) to view the recorded demonstration offline. Leave the accompanying CSV and text files in the same folder so the evidence links work.

## Run it live

From a normal CMake build in the repository root, use the command for your OS.

| Linux | Windows PowerShell |
| --- | --- |
| `./build/spacecraft_tools demo` | `.\build\Release\spacecraft_tools.exe demo` |

On Linux, extract the `spacecraft-linux.tar.gz` archive inside the downloaded GitHub Actions artifact to retain executable permissions. From an extracted CI package, use `./bin/spacecraft_tools demo` on Linux or `.\bin\spacecraft_tools.exe demo` in Windows PowerShell. The runner finds the simulator beside it. Use `--output "path to demo"` to choose a different destination.

The terminal shows progress while FreeRTOS runs two nine-second missions. Allow roughly half a minute on a typical host. Open `results/demo/index.html` after both runs pass trace validation. For the packaged recording, open `demo/index.html` directly.

## What to show

1. Explain the three kinds of traffic. Telemetry reports spacecraft status, ground commands ask the spacecraft to act, and emergency traffic represents simulated faults.
2. Point to launch, ascent, and orbit insertion. In the dynamic configuration, ground commands move ahead of telemetry during ascent. In the static configuration, those two priorities stay fixed. Emergency processing retains its higher priority in both.
3. Compare the measured rows. **Processed** is the number of messages handled. **P95 ticks** is the delay within which about 95% of handled messages finished. **Misses** are handled messages that exceeded their deadlines. **Drops** are messages rejected by a full queue.
4. Open the raw event log and final counters to show how the dashboard values can be checked. The validation confirms that every accepted message completed, the queues emptied, and the logger lost no events.

The demo uses synthetic traffic and host timing. Each panel represents one run. Only the priority policy changes between the two demo runs. Policy changes can also affect how often producer tasks run and therefore how much traffic they offer.


## Testing and repeated trials

Run `cmake -DPRESENTATION_RUNS=6 -P cmake/test.cmake` from the source directory on Windows or Linux. After the native suite passes, it runs six paired trials under the same settings as the demo. Dynamic runs first in odd-numbered pairs and static runs first in even-numbered pairs. All runs execute sequentially on the same host.

Open `build/presentation/summary.md` for the test status and measured ranges. The simulator package includes the same summary at `evidence/summary.md`. Its links lead to the test logs, the per-run CSV, and the raw event and counter records. Use each policy's command and telemetry P95 range alongside processed volume, deadlines, and drops.

Linux and Windows use different host clocks. Report the runner when quoting timing, and interpret the ranges as observations from these trials.
