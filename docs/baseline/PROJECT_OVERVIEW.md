# FreeRTOS spacecraft communications simulator

The project uses a host-based FreeRTOS simulator to study how scheduling affects message delivery during a spacecraft mission. It represents spacecraft status updates, ground commands, and emergency notifications as synthetic traffic.

The central question is how a scheduling policy affects the time required to handle messages and the amount of traffic processed as the mission advances. A practical comparison records both latency and volume. It also accounts for missed deadlines and dropped arrivals.

The expected demonstration shows a mission progressing across three phases and presents evidence that can be checked against the event log and final counts. Results describe simulator behavior on the host and workload used for the test.

- [Mission scenario](MISSION_SCENARIO.md)
- [Terms and metrics](TERMS_AND_METRICS.md)
