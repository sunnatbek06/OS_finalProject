# Testing baseline for Singla Vaidant

This starter package records behavior that can be checked from simulator output. The shared cases cover mission progression, message accounting, and invalid input. The platform plans add Linux and Windows filesystem checks. The fixtures are small test inputs.

| File | Use |
| --- | --- |
| [Acceptance cases](ACCEPTANCE_CASES.md) | Shared cases and their expected outcomes |
| [Linux smoke plan](linux/SMOKE_TEST.md) | Run and record a mission on Linux |
| [Windows smoke plan](windows/SMOKE_TEST.md) | Run and record a mission on Windows, including paths with spaces and Korean characters |
| [Mission CSV](fixtures/mission-events.csv), [matching counters](fixtures/mission-counts.txt), [mismatched counters](fixtures/mismatched-counts.txt) | Verify that the trace validator accepts consistent evidence and rejects a counter mismatch |

The fixture is adapted from the current repository's C validator unit tests. Its events are ordered by tick for readability and can be used as a fixed reference when testing later revisions. The fixture numbers are synthetic test data. [Fixture source](https://github.com/sunnatbek06/FreeRTOSproject/blob/ae891f19c46d7495c680cb98150e2d0d36994f60/tests/tests.c)

## Import into the new repository

Extract the ZIP into your checkout of the new repository so that this file is at `tests/baseline/README.md`. Run these commands from the repository root on your checked-out branch.

```sh
git add -- tests/baseline
git commit -m "Import simulator testing baseline" -- tests/baseline
git push -u origin HEAD
```

Once a simulator build is available, use the shared cases and the plan for your operating system.
