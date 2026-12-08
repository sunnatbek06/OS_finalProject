# Experiment evidence

The five ZIP files contain the source traces for 72 earlier Linux missions. The [experiment protocol](../docs/EXPERIMENTS.md) defines their workloads. The [historical technical report](../docs/TECHNICAL_REPORT.md) explains their results and cites the tested revision.

| Suite | Missions | Recorded output |
| --- | ---: | --- |
| Original experiment matrix | 27 | [Original traces](full-27-runs.zip) |
| Revised matrix | 27 | [Repetition 1](freertos-full-repetition-1.zip), [repetition 2](freertos-full-repetition-2.zip), [repetition 3](freertos-full-repetition-3.zip) |
| CPU contention | 18 | [Contention traces](contention-18-runs.zip) |

The [analysis folder](analysis) contains derived metrics, validation records, and archive checksums. The current `spacecraft_tools review` command verifies the archived traces and rebuilds the tables. The standard test command also runs that audit. [Current build and test instructions](../docs/IMPLEMENTATION_GUIDE.md).

The [original assessment package](https://github.com/sunnatbek06/FreeRTOSproject/tree/308840183d1cebd21c015b7b9e9c5e350e18c19f/deliverables) includes the dated reports, slides, and supplemental ZIP. The [prior source and modular evidence](https://github.com/sunnatbek06/FreeRTOSproject/tree/308840183d1cebd21c015b7b9e9c5e350e18c19f) and [course submission checklist](https://github.com/sunnatbek06/FreeRTOSproject/blob/b5650c11e83005405d63ad847d3f437077b06dc4/docs/SUBMISSION_CHECKLIST.md) remain in their original revisions.
