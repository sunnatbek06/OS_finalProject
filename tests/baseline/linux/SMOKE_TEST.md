# Linux smoke test

1. Follow the new repository's Linux setup instructions. Record the distribution, version, and source revision.
2. Run [cases T01–T03](../ACCEPTANCE_CASES.md) with the Linux build. Keep the event CSV and diagnostic output in separate files.
3. Repeat the successful mission with a result directory that contains spaces, such as `Linux smoke results`. Confirm that the generated CSV and counters remain readable by the analysis tool.
4. Record the exit status, phase order, and final counts. Keep the CSV and diagnostics with the test result.

This plan carries forward the Linux runtime and file-output coverage from the original repository. [Linux test registration](https://github.com/sunnatbek06/FreeRTOSproject/blob/ae891f19c46d7495c680cb98150e2d0d36994f60/tests/linux/CMakeLists.txt)
