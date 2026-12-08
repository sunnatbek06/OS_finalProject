# Simulator acceptance cases

Use the current build instructions for the executable names and options. Check the results at the simulator boundary using the exit status, event trace, and final counters.

| Case | Action | Expected outcome |
| --- | --- | --- |
| T01 | Start a mission with a supported configuration. | The mission reaches launch, ascent, and orbit insertion in order and records one completion. |
| T02 | Inspect the event trace and final counters for a completed mission. | Every accepted message is processed, the queues drain, and trace counts agree with the final counters. Event logger losses are visible in the diagnostics. |
| T03 | Supply an unsupported scheduling policy or an invalid duration. | The simulator reports an input error and exits before starting a mission. |
| T04 | Validate [the event fixture](fixtures/mission-events.csv) with [the matching counters](fixtures/mission-counts.txt). | Validation passes. The telemetry event at its deadline counts as on time. |
| T05 | Validate the same CSV with [the mismatched counters](fixtures/mismatched-counts.txt). | Validation fails because the reported telemetry count differs from the trace. |
| T06 | Compare runs with two scheduling policies under identical settings. | Record the selected policy and phase behavior. Compare processed volume, deadline misses, and drops before interpreting latency. |

Record the case ID, source revision, OS version, actual outcome, and evidence location. Retain measured deadline misses and drops when the trace validates. They describe the workload and should appear in the results.

The fixture cases are adapted from the existing validator tests, and phase and policy checks come from the native mission suite. [Validator tests](https://github.com/sunnatbek06/FreeRTOSproject/blob/ae891f19c46d7495c680cb98150e2d0d36994f60/tests/tests.c) · [Native mission checks](https://github.com/sunnatbek06/FreeRTOSproject/blob/ae891f19c46d7495c680cb98150e2d0d36994f60/tests/common/mission.cmake)
