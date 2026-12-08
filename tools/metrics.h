#ifndef SPACECRAFT_METRICS_H
#define SPACECRAFT_METRICS_H
#include "trace.h"

typedef struct {
  unsigned *latencies;
  size_t processed, capacity, misses, drops;
  unsigned depth;
} Metrics;

extern const char metricsColumns[];
extern const char summaryColumns[];

int metricsAdd(Metrics *metrics, const TraceRow *row);
int metricsByChannel(const Trace *trace, Metrics metrics[TRACE_CHANNELS]);
double metricsPercentile(Metrics *metrics, double p);
int metricsWrite(FILE *file, Metrics *metrics, unsigned percentDigits);
void metricsFree(Metrics *metrics);
int summarizeTrace(FILE *file, const Trace *trace, const char *prefix, int messageChannelsOnly);
#endif
