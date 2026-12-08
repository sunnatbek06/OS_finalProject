#include "tools.h"
#include <stdlib.h>
#include <string.h>

const Scenario matrixScenarios[9] = {
  {"E1_dynamic_baseline", DYNAMIC, 1, 16, 3000, 0},
  {"E2_static", STATIC, 1, 16, 3000, 0},
  {"E3_equal", EQUAL, 1, 16, 3000, 0},
  {"E4_inverted", INVERTED, 1, 16, 3000, 0},
  {"E5_small_queue", DYNAMIC, 1, 2, 3000, 0},
  {"E6_moderate_stress", DYNAMIC, 10, 16, 3000, 0},
  {"E7_heavy_stress", DYNAMIC, 50, 16, 3000, 0},
  {"E8_emergency_burst", DYNAMIC, 1, 16, 100, 0},
  {"E9_transition_repeat", DYNAMIC, 1, 16, 3000, 0}
};

const Scenario contentionScenarios[6] = {
  {"C1_dynamic", DYNAMIC, 1, 16, 100, 40000},
  {"C2_static", STATIC, 1, 16, 100, 40000},
  {"C3_equal", EQUAL, 1, 16, 100, 40000},
  {"C4_inverted", INVERTED, 1, 16, 100, 40000},
  {"C5_small_queue", DYNAMIC, 1, 2, 100, 40000},
  {"C6_lower_demand", DYNAMIC, 1, 16, 100, 20000}
};

static const Scenario demoScenarios[] = {
  {"dynamic_demo", DYNAMIC, 1, 4, 100, 40000},
  {"static_demo", STATIC, 1, 4, 100, 40000}
};

static int parseOptions(ExperimentOptions *options, int argc, char **argv, const char *mode) {
  int matrix = !strcmp(mode, "matrix"), demo = !strcmp(mode, "demo");
  int benchmark = !strcmp(mode, "benchmark");
  const char *output = matrix ? "results/matrix" : demo ? "results/demo" :
                       benchmark ? "results/benchmark" : "results/contention";
  const char *executable = NULL;
  options->duration = matrix ? 60 : (demo || benchmark) ? 9 : 15;
  options->repetitions = demo ? 1 : benchmark ? 6 : 3;
  options->first = 1;
  for (int i = 0; i < argc; i += 2) {
    if (i + 1 == argc) return 0;
    const char *option = argv[i], *value = argv[i + 1];
    if (!strcmp(option, "--output") && *value) output = value;
    else if (!strcmp(option, "--executable") && *value) executable = value;
    else if (!strcmp(option, "--duration") && matrix) {
      if (!parseUnsigned(value, 9, 3600, &options->duration)) return 0;
    } else if (!strcmp(option, "--repetitions") && !demo) {
      if (!parseUnsigned(value, 1, 20, &options->repetitions)) return 0;
    } else if (!strcmp(option, "--repetition-start") && matrix) {
      if (!parseUnsigned(value, 1, 20, &options->first)) return 0;
    } else return 0;
  }
  if (!(executable ? absolutePath(options->executable, executable) : siblingSimulator(options->executable))) {
    fputs("Cannot locate the simulator. Supply --executable.\n", stderr);
    return 0;
  }
  return absolutePath(options->output, output);
}

static FILE *openOutput(const char *directory, const char *name) {
  char path[PATH_CAP];
  if (!pathJoin(path, directory, name)) return NULL;
  FILE *file = fopen(path, "w");
  if (!file) perror(path);
  return file;
}

static int closeOutput(FILE *file) {
  if (!file) return 0;
  int good = !ferror(file);
  if (fclose(file) == EOF) good = 0;
  if (!good) fputs("Could not write experiment output\n", stderr);
  return good;
}

int runScenario(const ExperimentOptions *options, const Scenario *scenario,
                unsigned repetition, ScenarioRun *run) {
  char name[64], events[PATH_CAP], diagnostics[PATH_CAP];
  snprintf(run->id, sizeof run->id, "%s_r%u", scenario->name, repetition);
  snprintf(name, sizeof name, "%s.csv", run->id);
  if (!pathJoin(events, options->output, name)) return 0;
  snprintf(name, sizeof name, "%s.txt", run->id);
  if (!pathJoin(diagnostics, options->output, name)) return 0;

  char duration[16], stress[16], depth[16], interval[16], service[16];
  snprintf(duration, sizeof duration, "%u", options->duration);
  snprintf(stress, sizeof stress, "%u", scenario->stress);
  snprintf(depth, sizeof depth, "%u", scenario->depth);
  snprintf(interval, sizeof interval, "%u", scenario->interval);
  snprintf(service, sizeof service, "%u", scenario->service);
  const char *const args[] = {
    options->executable, "--policy", policyName(scenario->policy), "--duration", duration,
    "--stress", stress, "--telemetry-queue", depth, "--emergency-interval", interval,
    "--service-us", service, "--run-id", run->id, NULL
  };
  printf("Running %s (%u seconds of mission time)\n", run->id, options->duration);
  fflush(stdout);
  int code = hostRun(args, events, diagnostics, NULL, options->duration * 2 + 30);
  if (code != 0) {
    fprintf(stderr, "%s exited with %d. Diagnostics: %s\n", run->id, code, diagnostics);
    return 0;
  }
  if (!traceRead(events, &run->trace) ||
      !traceValidate(&run->trace, diagnostics, options->duration, &run->result)) return 0;
  if (strcmp(run->trace.rows[0].run, run->id)) {
    fprintf(stderr, "Unexpected run ID in %s\n", events);
    return 0;
  }
  printf("Validated %s: %zu events; queues drained\n", run->id, run->trace.count);
  return 1;
}

static int runMatrix(const ExperimentOptions *options) {
  FILE *manifest = openOutput(options->output, "matrix_manifest.csv");
  FILE *summary = openOutput(options->output, "matrix_summary.csv");
  int good = manifest && summary;
  if (good) {
    fputs("scenario,repetition,run_id,exit_code,events_csv,diagnostics_file,final_counts\n", manifest);
    fprintf(summary, "scenario,repetition,policy,stress,telemetry_queue,emergency_interval_ms,"
                     "duration_seconds,%s\n", summaryColumns);
  }
  for (unsigned i = 0; good && i < sizeof matrixScenarios / sizeof matrixScenarios[0]; ++i) {
    const Scenario *scenario = &matrixScenarios[i];
    for (unsigned rep = options->first; good && rep < options->first + options->repetitions; ++rep) {
      ScenarioRun run = {0};
      good = runScenario(options, scenario, rep, &run);
      if (good) {
        char prefix[128];
        snprintf(prefix, sizeof prefix, "%s,%u,%s,%u,%u,%u,%u,", scenario->name, rep,
                 policyName(scenario->policy), scenario->stress, scenario->depth,
                 scenario->interval, options->duration);
        fprintf(manifest, "%s,%u,%s,0,%s.csv,%s.txt,COUNTS", scenario->name, rep, run.id, run.id, run.id);
        static const char *const suffixes[] = {"tel", "cmd", "emg"};
        for (unsigned channel = 0; channel < TRACE_CHANNELS; ++channel) {
          const char *suffix = suffixes[channel];
          TraceCounts counts = run.result.counts[channel];
          fprintf(manifest, " sent_%s=%u processed_%s=%u dropped_%s=%u",
                  suffix, counts.sent, suffix, counts.processed, suffix, counts.dropped);
        }
        fputs(" dropped_log=0 remaining=0/0/0/0\n", manifest);
        good = summarizeTrace(summary, &run.trace, prefix, 0) && !ferror(manifest);
      }
      traceFree(&run.trace);
    }
  }
  int manifestClosed = closeOutput(manifest);
  return closeOutput(summary) && manifestClosed && good;
}

static int writeJsonString(FILE *file, const char *text) {
  fputc('"', file);
  for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
    if (*p == '"' || *p == '\\') fprintf(file, "\\%c", *p);
    else if (*p < 32) fprintf(file, "\\u%04x", (unsigned)*p);
    else fputc(*p, file);
  }
  return fputc('"', file) != EOF;
}

static int runContention(const ExperimentOptions *options) {
  FILE *manifest = openOutput(options->output, "manifest.json");
  if (!manifest) return 0;
  int good = fputs("[\n", manifest) != EOF;
  unsigned saved = 0;
  for (unsigned rep = 1; good && rep <= options->repetitions; ++rep) {
    for (unsigned i = 0; good && i < sizeof contentionScenarios / sizeof contentionScenarios[0]; ++i) {
      const Scenario *scenario = &contentionScenarios[i];
      ScenarioRun run = {0};
      good = runScenario(options, scenario, rep, &run);
      if (good) {
        fprintf(manifest, "%s{\"run_id\":\"%s\",\"policy\":\"%s\",\"service_us\":%u,"
                          "\"telemetry_queue\":%u,\"command\":[",
                saved++ ? ",\n" : "", run.id, policyName(scenario->policy), scenario->service, scenario->depth);
        writeJsonString(manifest, options->executable);
        fprintf(manifest, ",\"--policy\",\"%s\",\"--duration\",\"%u\",\"--stress\",\"%u\","
                          "\"--telemetry-queue\",\"%u\",\"--emergency-interval\",\"%u\","
                          "\"--service-us\",\"%u\",\"--run-id\",\"%s\"],\"validation\":",
                policyName(scenario->policy), options->duration, scenario->stress,
                scenario->depth, scenario->interval, scenario->service, run.id);
        traceWriteValidation(manifest, &run.trace, &run.result, NULL);
        good = fputc('}', manifest) != EOF;
      }
      traceFree(&run.trace);
    }
  }
  fputs("\n]\n", manifest);
  return closeOutput(manifest) && good;
}

static int runDemo(const ExperimentOptions *options) {
  char report[PATH_CAP];
  if (!pathJoin(report, options->output, "index.html")) return 0;
  FILE *previous = fopen(report, "r");
  if (previous) {
    fclose(previous);
    if (remove(report)) {
      perror(report);
      return 0;
    }
  }

  ScenarioRun runs[2] = {0};
  int good = runScenario(options, &demoScenarios[0], 1, &runs[0]) &&
             runScenario(options, &demoScenarios[1], 1, &runs[1]) &&
             writeDashboard(options->output, demoScenarios, runs);
  for (unsigned i = 0; i < 2; ++i) traceFree(&runs[i].trace);
  if (good) printf("Open %s in a web browser.\n", report);
  return good;
}

int runExperiments(int argc, char **argv, const char *mode) {
  ExperimentOptions options;
  if (!parseOptions(&options, argc, argv, mode)) return 2;
  if (!makeDirectories(options.output)) return 1;
  if (!strcmp(mode, "demo")) return runDemo(&options) ? 0 : 1;
  if (!strcmp(mode, "benchmark")) return runBenchmark(&options, demoScenarios) ? 0 : 1;
  if (!strcmp(mode, "matrix")) return runMatrix(&options) ? 0 : 1;
  return runContention(&options) ? 0 : 1;
}

int checkSimulatorCli(const char *executable, const char *directory) {
  static const char *const cases[][2] = {
    {"--policy", "bogus"}, {"--duration", "8"}, {"--duration", "-1"}, {"--duration", "text"},
    {"--telemetry-queue", "0"}, {"--stress", "1001"}, {"--service-us", "1000001"},
    {"--emergency-interval", "99"}, {"--run-id", "bad,id"},
    {"--run-id", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"},
    {"--policy", NULL}, {"--unknown", NULL}, {"--service-us", "-0"}, {"--duration", " 9"}
  };
  char program[PATH_CAP], output[PATH_CAP], diagnostics[PATH_CAP];
  if (!absolutePath(program, executable) || !makeDirectories(directory) ||
      !pathJoin(output, directory, "cli.stdout") || !pathJoin(diagnostics, directory, "cli.stderr"))
    return 0;
  for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
    const char *const args[] = {program, cases[i][0], cases[i][1], NULL};
    int code = hostRun(args, output, diagnostics, NULL, 5);
    if (code != 2) {
      fprintf(stderr, "CLI case %zu (%s) returned %d; expected 2\n", i + 1, cases[i][0], code);
      return 0;
    }
  }
  printf("PASS: %zu invalid executable CLI cases\n", sizeof cases / sizeof cases[0]);
  return 1;
}
