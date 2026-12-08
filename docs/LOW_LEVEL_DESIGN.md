# Low-level design in C

Start with [the Pico firmware source](../examples/low_level_baseline/main.c). It runs on one RP2040 core with FreeRTOS and uses the project’s phase-dependent worker priorities. The [build and UART guide](../examples/low_level_baseline/README.md) covers flashing the Pico and exercising the queues from a serial terminal.

| C code | What it does |
| --- | --- |
| `Message` and `createWorker()` | Store the sequence, mission phase, and enqueue tick. Allocate FIFO queues with 16 telemetry slots, 16 command slots, and 8 emergency slots. |
| `enqueue()` and `worker()` | Send a copy to the queue with `xQueueSend()`. Block on `xQueueReceive()` until work arrives. Report a drop when the queue is full. |
| `applyPhase()` | Change the telemetry and ground-command worker priorities with `vTaskPrioritySet()`. The emergency task stays at priority 5. |
| `enqueueBatch()` and `missionController()` | Make all three workers runnable before the controller blocks. Read UART commands for phase changes and individual messages. |
| `main()` and the emergency worker | Configure UART and the onboard GPIO LED, start the scheduler, and pulse the LED when an emergency is handled. |

| Phase | Telemetry | Ground command | Emergency |
| --- | ---: | ---: | ---: |
| Launch | 3 | 2 | 5 |
| Ascent | 2 | 3 | 5 |
| Orbit insertion | 3 | 2 | 5 |

The boot demo runs all three phases. With one message in each queue, the emergency worker runs first. Telemetry runs before the ground command during launch and orbit insertion. During ascent, the ground command runs before telemetry.

The [host simulator’s module guide](LOW_LEVEL_CODE_VERSION.md) covers the separate Linux research implementation and its experiment workflow. The [original assessment PDF](../deliverables/Low_Level_Design.pdf) is available for reference.
