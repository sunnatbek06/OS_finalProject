# macOS setup

Use a Linux VM, container with a Linux kernel, or the project's GitHub Actions Linux runner for scheduler execution. The native simulator build targets Windows and Linux.

Build and verify the portable C analysis tools on macOS:

```sh
cmake -S . -B build-tools -DSPACECRAFT_HOST_TOOLS_ONLY=ON
cmake --build build-tools --parallel
ctest --test-dir build-tools --output-on-failure
./build-tools/spacecraft_tools review . results/review
```

These commands verify the C tools and preserved Linux evidence on macOS. Open any generated investor demo using a Mac browser by keeping the dashboard and its CSV and text files in the same directory.
