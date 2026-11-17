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
- Linux workflow and runtime evidence: pending execution when this version is
  pushed. The new workflow builds both targets and validates four policies plus
  optional CPU service. The original simulator evidence does not verify the new
  executable. No new 27-run experiment matrix is claimed here.
