# Windows smoke test

1. Follow the new repository's Windows setup instructions. Record the Windows version and source revision.
2. Run [cases T01–T03](../ACCEPTANCE_CASES.md) with the Windows executables. Save the CSV and diagnostics separately.
3. Repeat the successful test from a folder whose name contains spaces and Korean characters, such as `한글 경로`. Confirm the simulator launches and the tools can open the recorded CSV and write the analyzed output in that folder.
4. Record the exit status, the folder used, the phase order, and the final counts. Keep the CSV and diagnostics with the test result.

This plan carries forward the original executable and trace-path coverage. [Windows test registration](https://github.com/sunnatbek06/FreeRTOSproject/blob/ae891f19c46d7495c680cb98150e2d0d36994f60/tests/windows/CMakeLists.txt) · [Korean-path test](https://github.com/sunnatbek06/FreeRTOSproject/blob/ae891f19c46d7495c680cb98150e2d0d36994f60/tests/windows/unicode_paths.cmake)
