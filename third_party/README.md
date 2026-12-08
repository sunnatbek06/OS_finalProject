# FreeRTOS dependency

The source archive contains unmodified files from [FreeRTOS-Kernel V11.1.0](https://github.com/FreeRTOS/FreeRTOS-Kernel/releases/tag/V11.1.0). The [upstream revision](FreeRTOS-REVISION) identifies the exact commit. The archive includes the kernel, heap_4 allocator, Linux and Windows ports, headers, and upstream build files. It carries the [FreeRTOS MIT license](FreeRTOS-LICENSE.md).

CMake verifies the archive's SHA-256 checksum and extracts it into the build directory. A source download contains everything the project needs after the C toolchain is installed.
