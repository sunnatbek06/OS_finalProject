# FreeRTOS low-level baseline on RP2040

[main.c](main.c) is the complete application. It creates three FreeRTOS queues and three worker tasks for telemetry, ground commands, and emergencies. The mission controller applies the project’s dynamic priority policy and queues one message for each worker before it blocks. The emergency task pulses the Pico’s onboard LED.

| Phase | Telemetry priority | Command priority | Emergency priority |
| --- | ---: | ---: | ---: |
| Launch | 3 | 2 | 5 |
| Ascent | 2 | 3 | 5 |
| Orbit insertion | 3 | 2 | 5 |

## Build and flash

Use an original Raspberry Pi Pico, an Arm GNU `arm-none-eabi` toolchain, CMake, [Pico SDK 1.5.1](https://github.com/raspberrypi/pico-sdk/tree/1.5.1), and the full [FreeRTOS Kernel V11.1.0](https://github.com/FreeRTOS/FreeRTOS-Kernel/tree/V11.1.0). The simulator’s host-only kernel archive omits the RP2040 port.

Run from the repository root with the toolchain on your PATH.

```sh
cmake -S examples/low_level_baseline -B build/pico-baseline \
  -DPICO_SDK_PATH=/path/to/pico-sdk \
  -DFREERTOS_KERNEL_PATH=/path/to/FreeRTOS-Kernel
cmake --build build/pico-baseline --parallel
```

Hold BOOTSEL while connecting the Pico over USB. Copy `build/pico-baseline/spacecraft_baseline.uf2` to the mounted `RPI-RP2` drive.

## Watch the scheduler

Connect a **3.3 V USB-to-UART adapter** with adapter RX to Pico GP0 (TX), adapter TX to Pico GP1 (RX), and common ground. Open the adapter at **115200 baud, 8 data bits, no parity, 1 stop bit**. Reset the Pico with the terminal open to see all three phases. Each phase should print its priorities, then show the emergency worker first, followed by the higher- and lower-priority workers.

| Key | Action |
| --- | --- |
| `1`, `2`, `3` | Select launch, ascent, or orbit insertion and enqueue one message per queue |
| `b` | Enqueue all three messages in the active phase |
| `t` | Enqueue a telemetry status message |
| `c` | Enqueue a ground-command ping |
| `e` | Enqueue an emergency and pulse the LED when its worker handles it |

Send one phase key at a time to compare dispatch order with empty queues. The serial trace shows the phase captured when each message was queued, its sequence number, the worker’s current priority, and the time spent waiting in ticks. A full queue emits a `drop` record. Keep UART tracing enabled for demonstration and use a separate measurement setup for timing benchmarks.
