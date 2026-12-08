#include "tools.h"
#include <errno.h>

typedef struct {
  double min, max;
} Range;

typedef struct {
  Range commands, commandP95, telemetryP95;
  size_t emergencyOnTime, emergencyProcessed, missed, dropped;
} PolicyTotals;

static void addToRange(Range *range, double value, int first) {
  if (first || value < range->min) range->min = value;
  if (first || value > range->max) range->max = value;
}

static int recordTrial(FILE *csv, const Scenario *scenario, const ScenarioRun *run,
                       unsigned repetition, unsigned position, PolicyTotals *totals) {
  Metrics metrics[TRACE_CHANNELS] = {{0}};
  int good = metricsByChannel(&run->trace, metrics);
  for (unsigned channel = 0; good && channel < TRACE_CHANNELS; ++channel) {
    Metrics *result = &metrics[channel];
    double p95 = metricsPercentile(result, 0.95);
    good = fprintf(csv, "%s,%u,%u,%s,%s,%zu,%.3f,%zu,%zu,%u,%u,%s.csv,%s.txt\n",
                   run->id, repetition, position, policyName(scenario->policy),
                   traceChannelName(channel), result->processed, p95, result->misses,
                   result->drops, result->depth, run->result.finishTick, run->id, run->id) >= 0;

    if (channel == TRACE_COMMAND) {
      addToRange(&totals->commands, (double)result->processed, repetition == 1);
      addToRange(&totals->commandP95, p95, repetition == 1);
    } else if (channel == TRACE_TELEMETRY) {
      addToRange(&totals->telemetryP95, p95, repetition == 1);
    } else {
      totals->emergencyProcessed += result->processed;
      totals->emergencyOnTime += result->processed - result->misses;
    }
    totals->missed += result->misses;
    totals->dropped += result->drops;
  }
  for (unsigned channel = 0; channel < TRACE_CHANNELS; ++channel)
    metricsFree(&metrics[channel]);
  return good;
}

static void writeSummary(FILE *file, const ExperimentOptions *options,
                         const Scenario scenarios[2], const PolicyTotals totals[2]) {
#if defined(_WIN32)
  const char *host = "Windows";
#elif defined(__linux__)
  const char *host = "Linux";
#else
  const char *host = "External simulator";
#endif
  fprintf(file, "## Repeated scheduling trials on %s\n\n", host);
  fprintf(file, "%u paired trials, %u simulated seconds per run, %u telemetry queue slots, "
                "loop stress %u, %u us of requested thread CPU service per command, and a "
                "%u ms emergency interval. Both policies used the same settings. "
                "The first policy alternated by trial. All traces passed validation.\n\n",
          options->repetitions, options->duration, scenarios[0].depth, scenarios[0].stress,
          scenarios[0].service, scenarios[0].interval);
  fputs("| Policy | Runs | Commands processed per run | Command P95 (ticks) | Telemetry P95 (ticks) | "
        "Emergencies on time | Deadline misses | Queue drops |\n"
        "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |\n", file);
  for (unsigned i = 0; i < 2; ++i) {
    const PolicyTotals *total = &totals[i];
    fprintf(file, "| %s | %u | %.0f to %.0f | %.1f to %.1f | %.1f to %.1f | "
                  "%zu/%zu | %zu | %zu |\n",
            policyName(scenarios[i].policy), options->repetitions, total->commands.min,
            total->commands.max, total->commandP95.min, total->commandP95.max,
            total->telemetryP95.min, total->telemetryP95.max, total->emergencyOnTime,
            total->emergencyProcessed, total->missed, total->dropped);
  }
  fputs("\nP95 is the delay within which roughly 95% of processed messages finish. "
        "The table shows the minimum and maximum of the per-run P95 values. "
        "Emergency counts, deadline misses, and queue drops are totals across the runs. "
        "Queue drops count rejected arrivals.\n\n"
        "These runs describe synthetic traffic on this host. Host tick timing and source scheduling "
        "affect the measurements. Compare policies within each host and include the processed volume.\n\n"
        "[Per-run metrics CSV](benchmark.csv)\n\n"
        "| Trial | Dynamic | Static |\n| ---: | --- | --- |\n", file);
  for (unsigned rep = 1; rep <= options->repetitions; ++rep) {
    fprintf(file, "| %u | [Events](%s_r%u.csv) / [Counters](%s_r%u.txt) | "
                  "[Events](%s_r%u.csv) / [Counters](%s_r%u.txt) |\n", rep,
            scenarios[0].name, rep, scenarios[0].name, rep,
            scenarios[1].name, rep, scenarios[1].name, rep);
  }
}

int runBenchmark(const ExperimentOptions *options, const Scenario scenarios[2]) {
  char metricsPath[PATH_CAP], summaryPath[PATH_CAP], pendingSummary[PATH_CAP];
  if (!pathJoin(metricsPath, options->output, "benchmark.csv") ||
      !pathJoin(summaryPath, options->output, "summary.md") ||
      !pathJoin(pendingSummary, options->output, "summary.md.tmp")) return 0;
  if (remove(summaryPath) && errno != ENOENT) {
    perror(summaryPath);
    return 0;
  }

  FILE *csv = fopen(metricsPath, "w");
  if (!csv) {
    perror(metricsPath);
    return 0;
  }
  int good = fputs("run_id,repetition,position,policy,channel,processed,p95_ticks,deadline_misses,"
                   "queue_drops,peak_observed_queue,finish_tick,events_csv,diagnostics_file\n", csv) != EOF;
  PolicyTotals totals[2] = {0};
  for (unsigned rep = 1; good && rep <= options->repetitions; ++rep) {
    for (unsigned position = 0; good && position < 2; ++position) {
      unsigned policy = (rep - 1 + position) % 2;
      ScenarioRun run = {0};
      good = runScenario(options, &scenarios[policy], rep, &run) &&
             recordTrial(csv, &scenarios[policy], &run, rep, position + 1, &totals[policy]);
      traceFree(&run.trace);
    }
  }
  if (fclose(csv) == EOF) good = 0;
  if (!good) {
    fprintf(stderr, "Benchmark incomplete. See %s and the raw traces.\n", metricsPath);
    return 0;
  }

  FILE *summary = fopen(pendingSummary, "w");
  if (!summary) {
    perror(pendingSummary);
    return 0;
  }
  writeSummary(summary, options, scenarios, totals);
  good = !ferror(summary);
  if (fclose(summary) == EOF) good = 0;
  if (!good || rename(pendingSummary, summaryPath)) {
    fprintf(stderr, "Could not write %s\n", summaryPath);
    remove(pendingSummary);
    return 0;
  }
  printf("Wrote %s\n", summaryPath);
  return 1;
}
