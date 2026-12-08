#include "metrics.h"
#include <stdlib.h>
#include <string.h>

const char metricsColumns[] =
  "processed,median_latency_ticks,p95_latency_ticks,max_latency_ticks,"
  "deadline_misses,deadline_miss_percent,drop_events_logged,max_queue_depth";
const char summaryColumns[] =
  "run_id,phase,channel,processed,median_latency_ticks,p95_latency_ticks,max_latency_ticks,"
  "deadline_misses,deadline_miss_percent,drop_events_logged,max_queue_depth";

int metricsAdd(Metrics *metrics, const TraceRow *row) {
  if (row->depth > metrics->depth) metrics->depth = row->depth;
  if (!strcmp(row->event, "dropped")) ++metrics->drops;
  if (!traceProcessed(row)) return 1;
  if (metrics->processed == metrics->capacity) {
    if (metrics->capacity > (size_t)-1 / sizeof(unsigned) / 2) return 0;
    size_t capacity = metrics->capacity ? metrics->capacity * 2 : 64;
    unsigned *latencies = realloc(metrics->latencies, capacity * sizeof(unsigned));
    if (!latencies) return 0;
    metrics->latencies = latencies;
    metrics->capacity = capacity;
  }
  metrics->latencies[metrics->processed++] = row->latency;
  if (!strcmp(row->event, "deadline_miss")) ++metrics->misses;
  return 1;
}

int metricsByChannel(const Trace *trace, Metrics metrics[TRACE_CHANNELS]) {
  for (size_t i = 0; i < trace->count; ++i) {
    const TraceRow *row = &trace->rows[i];
    int channel = traceChannel(row);
    if (channel >= 0 && !metricsAdd(&metrics[channel], row)) return 0;
  }
  return 1;
}

static int compareUnsigned(const void *left, const void *right) {
  unsigned a = *(const unsigned *)left, b = *(const unsigned *)right;
  return (a > b) - (a < b);
}

double metricsPercentile(Metrics *metrics, double percentile) {
  if (!metrics->processed) return 0;
  qsort(metrics->latencies, metrics->processed, sizeof(unsigned), compareUnsigned);
  double index = (double)(metrics->processed - 1) * percentile;
  size_t lower = (size_t)index;
  unsigned first = metrics->latencies[lower];
  if (lower == metrics->processed - 1) return first;
  return first + (metrics->latencies[lower + 1] - first) * (index - (double)lower);
}

int metricsWrite(FILE *file, Metrics *metrics, unsigned percentDigits) {
  if (metrics->processed) {
    double median = metricsPercentile(metrics, 0.50);
    double p95 = metricsPercentile(metrics, 0.95);
    return fprintf(file, "%zu,%.3f,%.3f,%u,%zu,%.*f,%zu,%u\n",
      metrics->processed, median, p95, metrics->latencies[metrics->processed - 1],
      metrics->misses, (int)percentDigits, 100.0 * (double)metrics->misses / (double)metrics->processed,
      metrics->drops, metrics->depth) >= 0;
  }
  return fprintf(file, "0,,,,0,,%zu,%u\n", metrics->drops, metrics->depth) >= 0;
}

void metricsFree(Metrics *metrics) {
  free(metrics->latencies);
  *metrics = (Metrics){0};
}

typedef struct {
  const char *run, *phase, *channel;
  Metrics metrics;
} Group;

static int compareGroups(const void *left, const void *right) {
  const Group *a = left, *b = right;
  int result = strcmp(a->run, b->run);
  if (!result) result = strcmp(a->phase, b->phase);
  if (!result) result = strcmp(a->channel, b->channel);
  return result;
}

int summarizeTrace(FILE *file, const Trace *trace, const char *prefix, int messageChannelsOnly) {
  Group *groups = NULL;
  size_t count = 0, capacity = 0;
  int good = 1;
  for (size_t i = 0; good && i < trace->count; ++i) {
    const TraceRow *row = &trace->rows[i];
    int channel = traceChannel(row);
    if (channel < 0 && messageChannelsOnly) continue;
    Group key = {.run = row->run, .phase = row->phase,
                 .channel = channel < 0 ? row->channel : traceChannelName((unsigned)channel)};
    size_t j = 0;
    while (j < count && compareGroups(&key, &groups[j])) ++j;
    if (j == count) {
      if (count == capacity) {
        if (capacity > (size_t)-1 / sizeof key / 2) {
          good = 0;
          break;
        }
        size_t next = capacity ? capacity * 2 : 32;
        Group *expanded = realloc(groups, next * sizeof key);
        if (!expanded) {
          good = 0;
          break;
        }
        groups = expanded;
        capacity = next;
      }
      groups[count++] = key;
    }
    good = metricsAdd(&groups[j].metrics, row);
  }
  if (count > 1) qsort(groups, count, sizeof *groups, compareGroups);
  for (size_t i = 0; i < count; ++i) {
    Group *group = &groups[i];
    if (good)
      good = fprintf(file, "%s%s,%s,%s,", prefix, group->run, group->phase, group->channel) >= 0 &&
             metricsWrite(file, &group->metrics, 2);
    metricsFree(&group->metrics);
  }
  free(groups);
  if (!good) fputs("Could not write trace metrics\n", stderr);
  return good;
}
