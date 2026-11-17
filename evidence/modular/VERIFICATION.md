# Modular version verification

17 November 2026. This record is separate from the original 72-run evidence.

- All eight application translation units pass Clang C11 syntax checking with
  `-Wall -Wextra -Wpedantic -Werror` against real FreeRTOS V11.1.0 headers.
- The modular sources successfully compile and link with the real kernel,
  heap_4 and GCC_POSIX port on this Mac using a direct compiler invocation.
  This is an exploratory build; the supported CMake runtime remains Linux.
- Seventeen unit tests pass, including five new C configuration-parser tests.
  See `unit-tests.txt`. Parameterized subcases cover all numeric bounds, invalid
  inputs, each policy, run IDs and incomplete options.
- The linked executable passes all twelve CLI rejection cases before scheduler
  startup.
- Exploratory native Mac scheduling did **not** pass: a nine-second mission
  timed out after 40 wall-clock seconds, emitted only the CSV header, and had
  no final counters. `dynamic.csv` and `dynamic.txt` preserve that failed attempt.
  It is not evidence of a successful mission or of measured performance.
- Linux build, all 17 unit tests, all 12 CLI checks and **five real simulator
  runs passed** on commit `56dcbdd67c4033b0e28242a3e30270e79aed6c70`.
  Four runs exercise dynamic/static/equal/inverted policies; the fifth adds
  20,000 microseconds of measured thread CPU demand. All use nine-second missions
  and 100 ms emergency intervals. All traces reconcile accepted/completed counts,
  phase transitions, queue draining, deadline labels and zero logger loss.
- [Linux modular CI run](https://github.com/sunnatbek06/FreeRTOSproject/actions/runs/44038717449)
  passed; the original simulator's regression CI also passed (run 44038717531).
- [Raw Linux evidence artifact](https://github.com/sunnatbek06/FreeRTOSproject/actions/runs/44038717449/artifacts/14308282621)
  was downloaded, SHA256-verified and independently revalidated locally. See
  `linux-validation.json`. The assessment ZIP includes the original artifact,
  extracted traces and CI log. GitHub artifact retention is finite.
- Artifact SHA256: `519b2469bf13906234c466d79d3a9ab9abd621647d55560fd36d2122bbca56cc`.
- No new 27-run matrix is claimed. The five runs validate operation, not
  statistical equivalence or performance superiority. The earlier 72-run
  evidence remains attributed to the original executable.
