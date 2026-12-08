#include "tools.h"
#include <string.h>

static void usage(const char *program) {
  printf("Usage: %s COMMAND [OPTIONS]\n"
         "  analyze EVENTS.csv SUMMARY.csv\n"
         "  validate EVENTS.csv DIAGNOSTICS.txt [--duration SECONDS]\n"
         "  check-cli SIMULATOR [OUTPUT_DIRECTORY]\n"
         "  matrix [--executable FILE] [--output DIR] [--duration 9..3600]\n"
         "         [--repetitions 1..20] [--repetition-start 1..20]\n"
         "  contention [--executable FILE] [--output DIR] [--repetitions 1..20]\n"
         "  demo [--executable FILE] [--output DIR]\n"
         "  benchmark [--executable FILE] [--output DIR] [--repetitions 1..20]\n"
         "  review [REPOSITORY_ROOT [OUTPUT_DIRECTORY]]\n", program);
}

static int analyze(const char *source, const char *destination) {
  Trace trace;
  if (!traceRead(source, &trace)) return 1;
  FILE *out = fopen(destination, "w");
  int good = 0;
  if (out) {
    good = fprintf(out, "%s\n", summaryColumns) >= 0 && summarizeTrace(out, &trace, "", 0);
    if (fclose(out) == EOF) good = 0;
  }
  if (!good) fprintf(stderr, "Cannot write summary: %s\n", destination);
  traceFree(&trace);
  return good ? 0 : 1;
}

static int validate(const char *source, const char *diagnostics, unsigned duration) {
  Trace trace;
  if (!traceRead(source, &trace)) return 1;
  TraceRun run;
  int good = traceValidate(&trace, diagnostics, duration, &run);
  if (good) good = traceWriteValidation(stdout, &trace, &run, NULL) && putchar('\n') != EOF;
  traceFree(&trace);
  return good ? 0 : 1;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    usage(argv[0]);
    return 2;
  }
  const char *mode = argv[1];
  if (!strcmp(mode, "--help") || !strcmp(mode, "-h")) {
    usage(argv[0]);
    return 0;
  }
  if (!strcmp(mode, "analyze") && argc == 4)
    return analyze(argv[2], argv[3]);
  if (!strcmp(mode, "validate") && (argc == 4 || argc == 6)) {
    unsigned duration = 0;
    if (argc == 4 || (!strcmp(argv[4], "--duration") && parseUnsigned(argv[5], 9, 3600, &duration)))
      return validate(argv[2], argv[3], duration);
  }
  if (!strcmp(mode, "check-cli") && (argc == 3 || argc == 4))
    return checkSimulatorCli(argv[2], argc == 4 ? argv[3] : "results/cli") ? 0 : 1;
  if (!strcmp(mode, "review") && argc <= 4)
    return evidenceReview(argc >= 3 ? argv[2] : ".", argc == 4 ? argv[3] : "results/review") ? 0 : 1;
  if (!strcmp(mode, "demo") || !strcmp(mode, "matrix") ||
      !strcmp(mode, "contention") || !strcmp(mode, "benchmark")) {
    int result = runExperiments(argc - 2, argv + 2, mode);
    if (result != 2) return result;
  }
  usage(argv[0]);
  return 2;
}
