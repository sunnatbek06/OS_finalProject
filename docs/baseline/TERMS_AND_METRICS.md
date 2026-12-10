# Terms and metrics

| Term | Meaning |
| --- | --- |
| Scheduling policy | The rule for choosing which ready task receives processing time. |
| Accepted message | An arrival the simulator takes into its processing flow. |
| Processed message | An accepted message whose handling completes. A late completion still counts as processed. |
| Queue drop | An arrival rejected because the receiving queue had no room. |
| Deadline miss | A message completed after its deadline. Completion at the deadline is on time. |
| Latency | Time from message creation to completion. |
| FreeRTOS tick | The scheduler's unit for reported time. Host timers influence the relationship between ticks and elapsed time. |
| P95 latency | The delay within which roughly 95% of the processed messages completed. |
| Peak observed queue depth | The largest queue size recorded in the available samples. |
| Trace | The chronological events or event records captured during a run. |
| Final counters | Totals used to check whether recorded acceptance, completion, and drop counts agree. |

When quoting measurements in a report, include the host, workload, policy, source revision, and unit. Label evidence from a host simulation with the environment that generated it. [Project overview](PROJECT_OVERVIEW.md)
