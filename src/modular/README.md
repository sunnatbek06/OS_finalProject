# Modular spacecraft simulator

This C implementation backs both simulator executable names. Start with [main.c](main.c), then follow [runtime.c](runtime.c) for queue and task initialization, [mission.c](mission.c) for phase changes and shutdown, and [logging.c](logging.c) for trace output.

The mission task asks each producer to stop, waits for acknowledgments, and then places an end marker in each worker queue. The workers finish accepted messages before they acknowledge shutdown. The logger writes and flushes the final trace before the host exits.

See the [implementation guide](../../docs/IMPLEMENTATION_GUIDE.md) for builds and testing on Windows and Linux.
