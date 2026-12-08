#include "tools.h"
#include <string.h>

typedef struct {
  const char *name;
  const Scenario *scenarios;
  unsigned cases, duration, repetitions;
} Suite;

typedef struct {
  FILE *runs, *phases, *pooled, *validation, *hashes;
  unsigned completed, hashed;
} Review;

static const unsigned sortedChannels[] = {TRACE_COMMAND, TRACE_EMERGENCY, TRACE_TELEMETRY};
static const char reviewColumns[] =
  "channel,processed,median_ticks,p95_ticks,max_ticks,misses,miss_percent,drops,max_observed_depth";

static FILE *reviewFile(const char *directory, const char *name) {
  char path[PATH_CAP];
  if (!pathJoin(path, directory, name)) return NULL;
  FILE *file = fopen(path, "w");
  if (!file) perror(path);
  return file;
}

static int hashFile(Review *review, const char *key, const char *file, const char *work) {
  char output[PATH_CAP], diagnostics[PATH_CAP], hash[65];
  if (!pathJoin(output, work, "archive.stdout") || !pathJoin(diagnostics, work, "archive.stderr")) return 0;
  const char *const args[] = {SPACECRAFT_CMAKE, "-E", "sha256sum", file, NULL};
  if (hostRun(args, output, diagnostics, NULL, 10)) return 0;
  FILE *result = fopen(output, "r");
  if (!result) return 0;
  size_t length = fread(hash, 1, 64, result);
  fclose(result);
  hash[64] = '\0';
  if (length != 64 || strspn(hash, "0123456789abcdef") != 64) return 0;
  return fprintf(review->hashes, "%s\"%s\":\"%s\"", review->hashed++ ? ",\n" : "", key, hash) >= 0;
}

static int extract(Review *review, const Suite *suite, const char *archive, const char *key,
                   const char *directory, unsigned first, unsigned last) {
  if (!makeDirectories(directory) || !hashFile(review, key, archive, directory)) return 0;
  char output[PATH_CAP], diagnostics[PATH_CAP];
  if (!pathJoin(output, directory, "archive.stdout") ||
      !pathJoin(diagnostics, directory, "archive.stderr")) return 0;

  /* Extract only the expected flat trace names; unrelated ZIP entries are ignored. */
  char files[54][64];
  const char *args[61] = {SPACECRAFT_CMAKE, "-E", "tar", "xf", archive, "--"};
  size_t count = 0;
  for (unsigned i = 0; i < suite->cases; ++i) {
    for (unsigned rep = first; rep <= last; ++rep) {
      snprintf(files[count], sizeof files[0], "%s_r%u.csv", suite->scenarios[i].name, rep);
      args[6 + count] = files[count];
      ++count;
      snprintf(files[count], sizeof files[0], "%s_r%u.txt", suite->scenarios[i].name, rep);
      args[6 + count] = files[count];
      ++count;
    }
  }
  int code = hostRun(args, output, diagnostics, directory, 30);
  if (code) fprintf(stderr, "Could not extract %s. Diagnostics: %s\n", archive, diagnostics);
  return code == 0;
}

static int reviewRun(Review *review, const Suite *suite, const Scenario *scenario, unsigned repetition,
                     const char *directory, Metrics pooled[TRACE_CHANNELS]) {
  char runId[48], name[64], events[PATH_CAP], diagnostics[PATH_CAP];
  snprintf(runId, sizeof runId, "%s_r%u", scenario->name, repetition);
  snprintf(name, sizeof name, "%s.csv", runId);
  if (!pathJoin(events, directory, name)) return 0;
  snprintf(name, sizeof name, "%s.txt", runId);
  if (!pathJoin(diagnostics, directory, name)) return 0;

  Trace trace;
  if (!traceRead(events, &trace)) return 0;
  TraceRun run;
  int good = traceValidate(&trace, diagnostics, suite->duration, &run) &&
             !strcmp(trace.rows[0].run, runId);
  Metrics local[TRACE_CHANNELS] = {{0}};
  for (size_t i = 0; good && i < trace.count; ++i) {
    const TraceRow *row = &trace.rows[i];
    int channel = traceChannel(row);
    if (channel >= 0) good = metricsAdd(&local[channel], row) && metricsAdd(&pooled[channel], row);
  }
  for (unsigned i = 0; i < TRACE_CHANNELS; ++i) {
    unsigned channel = sortedChannels[i];
    if (good)
      good = fprintf(review->runs, "%s,%s,%s,%s,", suite->name, scenario->name,
                     runId, traceChannelName(channel)) >= 0 &&
             metricsWrite(review->runs, &local[channel], 3);
    metricsFree(&local[channel]);
  }
  if (good) {
    char prefix[64];
    snprintf(prefix, sizeof prefix, "%s,", suite->name);
    good = summarizeTrace(review->phases, &trace, prefix, 1) &&
           fputs(review->completed++ ? ",\n" : "\n", review->validation) != EOF &&
           traceWriteValidation(review->validation, &trace, &run, suite->name);
  }
  if (!good) fprintf(stderr, "Historical evidence failed: %s\n", events);
  traceFree(&trace);
  return good;
}

static int reviewSuite(Review *review, const Suite *suite, char directories[3][PATH_CAP]) {
  int good = 1;
  for (unsigned i = 0; good && i < suite->cases; ++i) {
    const Scenario *scenario = &suite->scenarios[i];
    Metrics pooled[TRACE_CHANNELS] = {{0}};
    for (unsigned rep = 1; good && rep <= suite->repetitions; ++rep)
      good = reviewRun(review, suite, scenario, rep, directories[rep - 1], pooled);
    for (unsigned j = 0; j < TRACE_CHANNELS; ++j) {
      unsigned channel = sortedChannels[j];
      if (good)
        good = fprintf(review->pooled, "%s,%s,%s,", suite->name, scenario->name,
                       traceChannelName(channel)) >= 0 &&
               metricsWrite(review->pooled, &pooled[channel], 3);
      metricsFree(&pooled[channel]);
    }
  }
  return good;
}

static int reviewArchives(Review *review, const char *root, const char *destination) {
  static const Suite suites[] = {
    {"original_2026_11_13", matrixScenarios, 9, 60, 3},
    {"full_rerun", matrixScenarios, 9, 60, 3},
    {"contention", contentionScenarios, 6, 15, 3}
  };
  for (unsigned i = 0; i < sizeof suites / sizeof suites[0]; ++i) {
    char directories[3][PATH_CAP];
    unsigned archives = i == 1 ? 3 : 1;
    for (unsigned j = 0; j < archives; ++j) {
      char key[64], name[64], archive[PATH_CAP];
      if (i == 0) strcpy(key, "evidence/full-27-runs.zip");
      else if (i == 1) snprintf(key, sizeof key, "evidence/freertos-full-repetition-%u.zip", j + 1);
      else strcpy(key, "evidence/contention-18-runs.zip");
      snprintf(name, sizeof name, "%s-%u", suites[i].name, j + 1);
      if (!pathJoin(directories[j], destination, name) || !pathJoin(archive, root, key) ||
          !extract(review, &suites[i], archive, key, directories[j],
                   j + 1, archives == 1 ? suites[i].repetitions : j + 1))
        return 0;
    }
    for (unsigned j = archives; j < suites[i].repetitions; ++j)
      strcpy(directories[j], directories[0]);
    if (!reviewSuite(review, &suites[i], directories)) return 0;
  }
  return 1;
}

int evidenceReview(const char *root, const char *destination) {
  char source[PATH_CAP], output[PATH_CAP], raw[PATH_CAP];
  if (!absolutePath(source, root) || !absolutePath(output, destination) ||
      !pathJoin(raw, output, "raw") || !makeDirectories(raw)) return 0;

  Review review = {
    .runs = reviewFile(output, "run_metrics.csv"),
    .phases = reviewFile(output, "phase_metrics.csv"),
    .pooled = reviewFile(output, "pooled_metrics.csv"),
    .validation = reviewFile(output, "validation.json"),
    .hashes = reviewFile(output, "SHA256SUMS.json")
  };
  int good = review.runs && review.phases && review.pooled && review.validation && review.hashes;
  if (good) {
    fprintf(review.runs, "suite,scenario,run,%s\n", reviewColumns);
    fprintf(review.phases, "suite,%s\n", summaryColumns);
    fprintf(review.pooled, "suite,scenario,%s\n", reviewColumns);
    fputc('[', review.validation);
    fputs("{\n", review.hashes);
    good = reviewArchives(&review, source, raw);
    fputs("\n]\n", review.validation);
    fputs("\n}\n", review.hashes);
  }
  FILE *files[] = {review.runs, review.phases, review.pooled, review.validation, review.hashes};
  for (unsigned i = 0; i < sizeof files / sizeof files[0]; ++i) {
    if (!files[i]) continue;
    if (ferror(files[i])) good = 0;
    if (fclose(files[i]) == EOF) good = 0;
  }
  if (good) printf("Validated %u archived missions and hashed %u original archives.\n",
                   review.completed, review.hashed);
  return good;
}
