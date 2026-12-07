#ifndef SPACECRAFT_TOOLS_H
#define SPACECRAFT_TOOLS_H
#include "host.h"
#include "metrics.h"
#include "config.h"

typedef struct {
  const char *name;
  Policy policy;
  unsigned stress, depth, interval, service;
} Scenario;

typedef struct {
  char id[48];
  Trace trace;
  TraceRun result;
} ScenarioRun;

extern const Scenario matrixScenarios[9];
extern const Scenario contentionScenarios[6];

int evidenceReview(const char *root, const char *destination);
int runExperiments(int argc, char **argv, const char *mode);
int checkSimulatorCli(const char *executable, const char *directory);
int writeDashboard(const char *directory, const Scenario scenarios[2], const ScenarioRun runs[2]);
#endif
