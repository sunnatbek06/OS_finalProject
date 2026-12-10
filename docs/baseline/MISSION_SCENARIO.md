# Mission scenario

The simulated mission progresses through three phases.

| Phase | Role in the scenario |
| --- | --- |
| Launch | Sets the initial communication workload and provides a baseline for comparison. |
| Ascent | Represents a change in communication demands and gives a phase in which to observe the scheduling policy. |
| Orbit insertion | Continues the mission to completion and provides a final period of traffic and deadline observations. |

The three kinds of messages have different purposes.

| Traffic | Meaning |
| --- | --- |
| Telemetry | Status updates sent by the simulated spacecraft. |
| Ground commands | Requests for the simulated spacecraft to perform an action. |
| Emergencies | Notifications of simulated faults that call for prompt handling. |

Use the same workload settings on the same host when comparing policies. Record when a policy changes the volume of traffic processed as well as the observed delays. [Measurement terms](TERMS_AND_METRICS.md)
