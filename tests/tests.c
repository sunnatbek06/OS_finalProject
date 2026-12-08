#include "trace.h"
#include "metrics.h"
#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REQUIRE(expression) do {                                                \
  if (!(expression)) {                                                          \
    fprintf(stderr, "Line %d: failed: %s\n", __LINE__, #expression); return 0;   \
  }                                                                            \
} while (0)

static const char header[] =
  "run_id,tick,phase,channel,event,queue_depth,latency_ticks,deadline_ticks\n";
static const char counts[] =
  "COUNTS sent_tel=1 processed_tel=1 dropped_tel=0 sent_cmd=1 processed_cmd=1 dropped_cmd=0 "
  "sent_emg=1 processed_emg=1 dropped_emg=0 dropped_log=0 remaining=0/0/0/0\n";
static const char *const lines[] = {
  "fixture,3000,ASCENT,phase,transition,0,0,0\r\n",
  "fixture,6000,ORBIT_INSERTION,phase,transition,0,0,0\r\n",
  "fixture,1,LAUNCH,telemetry,completed,1,100,100\r\n",
  "fixture,2,LAUNCH,command,completed,0,0,80\r\n",
  "fixture,3,LAUNCH,emergency,handled,0,0,20\r\n",
  "fixture,9000,ORBIT_INSERTION,mission,finished,0,0,0\r\n",
  "fixture,4,LAUNCH,monitor,telemetry_depth,7,0,0\r\n"
};

static int fixture(const char *events, int replaced, const char *replacement) {
  FILE *file = fopen(events, "wb");
  REQUIRE(file);
  fputs(header, file);
  for (int i = 0; i < (int)(sizeof lines / sizeof lines[0]); ++i)
    fputs(i == replaced ? replacement : lines[i], file);
  REQUIRE(fclose(file) == 0);
  return 1;
}

static int writeText(const char *path, const char *text) {
  FILE *file = fopen(path, "wb");
  REQUIRE(file);
  fputs(text, file);
  REQUIRE(fclose(file) == 0);
  return 1;
}

static int validate(const char *events, const char *diagnostics, int expected) {
  Trace trace;
  REQUIRE(traceRead(events, &trace));
  TraceRun run;
  int result = traceValidate(&trace, diagnostics, 9, &run);
  traceFree(&trace);
  REQUIRE(result == expected);
  return 1;
}

static int testConfig(void) {
  AppConfig config;
  configDefaults(&config);
  REQUIRE(config.duration == 30 && config.depth == 16 && config.stress == 1);
  REQUIRE(config.serviceUs == 0 && config.emergencyInterval == 3000);
  REQUIRE(config.policy == DYNAMIC && !strcmp(config.runId, "run1") && !config.eventsPath);
  char *valid[] = {"sim", "--duration", "9", "--policy", "equal", "--telemetry-queue", "256",
                   "--stress", "1000", "--emergency-interval", "100", "--service-us", "1000000",
                   "--run-id", "valid_123-", "--events", "folder with spaces/output.csv"};
  REQUIRE(configParse(&config, (int)(sizeof valid / sizeof valid[0]), valid) == 0);
  REQUIRE(config.duration == 9 && config.policy == EQUAL && config.depth == 256);
  REQUIRE(config.stress == 1000 && config.serviceUs == 1000000 && config.emergencyInterval == 100);
  REQUIRE(!strcmp(config.runId, "valid_123-") && !strcmp(config.eventsPath, valid[16]));
  unsigned value;
  REQUIRE(!parseUnsigned("99999999999999999999999999", 0, 3600, &value));
  REQUIRE(!parseUnsigned("+1", 0, 3600, &value));
  REQUIRE(!parseUnsigned("-0", 0, 3600, &value));
  REQUIRE(parseUnsigned("001", 0, 3600, &value) && value == 1);
  return 1;
}

static int testMetrics(void) {
  Metrics metrics = {0};
  REQUIRE(metricsPercentile(&metrics, 0.95) == 0);
  TraceRow row = {.event = "completed"};
  for (unsigned i = 5; i > 0; --i) {
    row.latency = i;
    REQUIRE(metricsAdd(&metrics, &row));
  }
  REQUIRE(metricsPercentile(&metrics, 0.5) == 3);
  double p95 = metricsPercentile(&metrics, 0.95);
  REQUIRE(p95 > 4.799 && p95 < 4.801);
  strcpy(row.event, "dropped");
  row.depth = 7;
  REQUIRE(metricsAdd(&metrics, &row));
  REQUIRE(metrics.drops == 1 && metrics.depth == 7 && metrics.processed == 5);
  metricsFree(&metrics);
  return 1;
}

static int testSummary(const char *events) {
  Trace trace;
  REQUIRE(traceRead(events, &trace));
  FILE *summary = tmpfile();
  REQUIRE(summary);
  REQUIRE(summarizeTrace(summary, &trace, "", 1));
  rewind(summary);
  char buffer[1024] = {0};
  REQUIRE(fread(buffer, 1, sizeof buffer - 1, summary) > 0);
  REQUIRE(strstr(buffer, "fixture,LAUNCH,telemetry,1,100.000,100.000,100,0,0.00,0,7"));
  fclose(summary);
  traceFree(&trace);
  return 1;
}

static int testEvidence(const char *events, const char *diagnostics) {
  REQUIRE(fixture(events, -1, NULL));
  REQUIRE(writeText(diagnostics, counts));
  REQUIRE(validate(events, diagnostics, 1));
  REQUIRE(testSummary(events));

  char altered[sizeof counts];
  static const char *const fields[] = {"dropped_log=", "remaining=", "processed_tel=", "sent_tel="};
  for (size_t i = 0; i < sizeof fields / sizeof fields[0]; ++i) {
    memcpy(altered, counts, sizeof counts);
    char *digit = strstr(altered, fields[i]) + strlen(fields[i]);
    *digit = *digit == '0' ? '1' : '2';
    REQUIRE(writeText(diagnostics, altered));
    REQUIRE(validate(events, diagnostics, 0));
  }
  REQUIRE(writeText(diagnostics, counts));
  REQUIRE(fixture(events, 0, "") && validate(events, diagnostics, 0));
  REQUIRE(fixture(events, 2, "fixture,1,LAUNCH,telemetry,completed,1,101,100\n") &&
          validate(events, diagnostics, 0));
  REQUIRE(fixture(events, 5, "fixture,8000,ORBIT_INSERTION,mission,finished,0,0,0\n") &&
          validate(events, diagnostics, 0));
  REQUIRE(fixture(events, 6, "other,4,LAUNCH,monitor,telemetry_depth,7,0,0\n") &&
          validate(events, diagnostics, 0));

  Trace trace;
  REQUIRE(fixture(events, 5, "fixture,4294967296000,ORBIT_INSERTION,mission,finished,0,0,0\n"));
  REQUIRE(!traceRead(events, &trace));
  REQUIRE(writeText(events, "run_id,phase\nfixture,LAUNCH\n"));
  REQUIRE(!traceRead(events, &trace));
  REQUIRE(writeText(events, "tick,event,phase,run_id,queue_depth,channel,deadline_ticks,latency_ticks,extra\r\n"
                           "0,completed,LAUNCH,\"fixture\",1,telemetry,100,0,\"quoted, column\"\r\n"));
  REQUIRE(traceRead(events, &trace));
  REQUIRE(trace.count == 1 && trace.rows[0].deadline == 100);
  traceFree(&trace);
  return 1;
}

int main(int argc, char **argv) {
  if (argc != 2) return 2;
  char events[4096], diagnostics[4096];
  int first = snprintf(events, sizeof events, "%s/test-events.csv", argv[1]);
  int second = snprintf(diagnostics, sizeof diagnostics, "%s/test-diagnostics.txt", argv[1]);
  if (first < 0 || first >= (int)sizeof events || second < 0 || second >= (int)sizeof diagnostics) return 2;
  if (!testConfig() || !testMetrics() || !testEvidence(events, diagnostics)) return 1;
  puts("PASS: C configuration, CSV parsing, aggregation and trace validation");
  return 0;
}
