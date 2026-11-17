# Modular spacecraft simulator

Eight complete C source files and two headers implement the second low-level
code version. Start with [main.c](main.c) and [the module/design guide](../../docs/LOW_LEVEL_CODE_VERSION.md).

Build from the repository root on Linux:

```sh
cmake -S . -B build
cmake --build build --target spacecraft_sim_modular
./build/spacecraft_sim_modular --duration 9 --run-id modular_demo
```

This target uses the existing FreeRTOS configuration and pinned V11.1.0 kernel.
It preserves the original simulation model and measurement limitations. Current
checks and runtime status are in [verification](../../evidence/modular/VERIFICATION.md).
