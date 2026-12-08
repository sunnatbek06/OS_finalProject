#ifndef SPACECRAFT_TRACE_H
#define SPACECRAFT_TRACE_H
#include <stddef.h>
#include <stdio.h>

enum { TRACE_TELEMETRY, TRACE_COMMAND, TRACE_EMERGENCY, TRACE_CHANNELS };
enum { TRACE_LAUNCH, TRACE_ASCENT, TRACE_ORBIT, TRACE_PHASES };

typedef struct {
  char run[48], phase[24], channel[24], event[32];
  unsigned tick, depth, latency, deadline;
} TraceRow;

typedef struct {
  TraceRow *rows;
  size_t count, capacity;
} Trace;

typedef struct {
  unsigned sent, processed, dropped;
} TraceCounts;

typedef struct {
  TraceCounts counts[TRACE_CHANNELS];
  unsigned transition[TRACE_PHASES], finishTick;
} TraceRun;

const char *traceChannelName(unsigned channel);
const char *tracePhaseName(unsigned phase);
int traceChannel(const TraceRow *row);
int tracePhase(const TraceRow *row);
int traceProcessed(const TraceRow *row);
int traceRead(const char *path, Trace *trace);
void traceFree(Trace *trace);
int traceValidate(const Trace *trace, const char *diagnostics, unsigned duration, TraceRun *result);
int traceWriteValidation(FILE *file, const Trace *trace, const TraceRun *run, const char *suite);
#endif
