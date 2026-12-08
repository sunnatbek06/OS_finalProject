# Simulator architecture

The simulator runs one host process with the FreeRTOS V11.1.0 kernel, heap_4 allocator, and the native Linux POSIX or Windows MSVC port. The inputs are synthetic telemetry, ground commands, and periodic fault messages.

## Tasks and queues

| Component | Behavior |
| --- | --- |
| Three producers | Send value-copied messages to separate FIFO queues. An arrival is counted as a drop if the queue is full. |
| Three workers | Process messages from those queues. Telemetry and command can perform a configurable amount of thread CPU work. Emergency messages use a dedicated high-priority worker. |
| Phase manager | Divides the requested duration into launch, ascent, and orbit insertion. Updates worker priorities and logs each transition. |
| Queue monitor and logger | Sample queue depth every 250 ticks and write events from a bounded event queue to CSV. |
| Mission controller | Stops producers, the monitor, and phase manager, then waits for them to acknowledge. It sends each worker an end marker so accepted messages finish first. It records completion and waits for the logger to flush before exiting. |

The default capacities are 16 telemetry records, 16 ground commands, 8 emergency messages, and 1,024 log events. Telemetry capacity can be set from 1 to 256. Queue or logger loss is recorded in the final counters.

## Scheduling

Values are telemetry worker priority / command worker priority. A larger number has higher priority.

| Policy | Launch | Ascent | Orbit insertion |
| --- | --- | --- | --- |
| Dynamic | 3 / 2 | 2 / 3 | 3 / 2 |
| Static | 3 / 2 | 3 / 2 | 3 / 2 |
| Equal | 2 / 2 | 2 / 2 | 2 / 2 |
| Inverted | 1 / 4 | 1 / 4 | 1 / 4 |

The emergency worker runs at priority 5. The mission controller runs at priority 7, the phase manager at 4, the producers at 2, and the logger and monitor at 1.

## Trace and validation

Latency is measured from message creation through completion in FreeRTOS ticks. The deadlines are 100 ticks for telemetry, 80 for commands, and 20 for emergencies. A message that exceeds its deadline still counts as processed. Queue peaks are observed samples. The validator checks the phase sequence, completion, final queue depths, logger loss, and agreement between the CSV and diagnostic counters.

The host requests a nominal 1,000 ticks per second. Timer resolution and scheduling affect actual elapsed time. The workload measures host scheduling with synthetic traffic.

- [C simulator sources](../src/modular)
- [Evidence and experiment tools](../tools)
- [Build and test guide](IMPLEMENTATION_GUIDE.md)
