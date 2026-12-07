#include "trace.h"

#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static const char *const channelNames[] = {"telemetry", "command", "emergency"};
static const char *const monitorNames[] = {"telemetry_depth", "command_depth", "emergency_depth"};
static const char *const phaseNames[] = {"LAUNCH", "ASCENT", "ORBIT_INSERTION"};
static const char *const suffixes[] = {"tel", "cmd", "emg"};
static const unsigned deadlines[] = {100, 80, 20};

const char *traceChannelName(unsigned channel) { return channelNames[channel]; }
const char *tracePhaseName(unsigned phase) { return phaseNames[phase]; }

int traceChannel(const TraceRow *row) {
  for (int i = 0; i < TRACE_CHANNELS; ++i)
    if (!strcmp(row->channel, channelNames[i]) ||
        (!strcmp(row->channel, "monitor") && !strcmp(row->event, monitorNames[i])))
      return i;
  return -1;
}

int tracePhase(const TraceRow *row) {
  for (int i = 0; i < TRACE_PHASES; ++i)
    if (!strcmp(row->phase, phaseNames[i])) return i;
  return -1;
}

int traceProcessed(const TraceRow *row) {
  return !strcmp(row->event, "completed") || !strcmp(row->event, "handled") ||
         !strcmp(row->event, "deadline_miss");
}

static int unsignedField(const char *value, unsigned *out) {
  unsigned number = 0;
  if (!*value) return 0;
  for (; *value >= '0' && *value <= '9'; ++value) {
    unsigned digit = (unsigned)(*value - '0');
    if (number > (UINT_MAX - digit) / 10) return 0;
    number = number * 10 + digit;
  }
  if (*value) return 0;
  *out = number;
  return 1;
}

/* Trace exports contain one record per line. Accept CRLF, optional quoted
 * fields and extra columns, while requiring the eight fields used by the tools. */
static size_t splitCsv(char *line, char **fields, size_t capacity) {
  char *source = line, *target = line;
  size_t count = 0;
  for (;;) {
    if (count == capacity) return 0;
    fields[count++] = target;
    if (*source == '"') {
      ++source;
      for (;;) {
        if (!*source) return 0;
        if (*source == '"') {
          ++source;
          if (*source != '"') break;
        }
        *target++ = *source++;
      }
    } else {
      while (*source && *source != ',') {
        if (*source == '"') return 0;
        *target++ = *source++;
      }
    }
    char separator = *source;
    if (separator == ',') ++source;
    *target++ = '\0';
    if (!separator) return count;
    if (separator != ',') return 0;
  }
}

static int readLine(FILE *file, char *line, size_t capacity) {
  if (!fgets(line, (int)capacity, file)) return ferror(file) ? -1 : 0;
  size_t length = strlen(line);
  if (length == capacity - 1 && line[length - 1] != '\n') return -1;
  line[strcspn(line, "\r\n")] = '\0';
  return 1;
}

static int fieldName(const char *source, char *target, size_t size) {
  size_t valid = strspn(source, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-");
  if (!valid || valid >= size || source[valid]) return 0;
  memcpy(target, source, valid + 1);
  return 1;
}

static int append(Trace *trace, TraceRow row) {
  if (trace->count == trace->capacity) {
    if (trace->capacity > (size_t)-1 / sizeof row / 2) return 0;
    size_t capacity = trace->capacity ? trace->capacity * 2 : 256;
    TraceRow *rows = realloc(trace->rows, capacity * sizeof row);
    if (!rows) return 0;
    trace->rows = rows;
    trace->capacity = capacity;
  }
  trace->rows[trace->count++] = row;
  return 1;
}

int traceRead(const char *path, Trace *trace) {
  *trace = (Trace){0};
  FILE *file = fopen(path, "r");
  if (!file) {
    perror(path);
    return 0;
  }
  static const char *const required[] = {
    "run_id", "tick", "phase", "channel", "event", "queue_depth", "latency_ticks", "deadline_ticks"
  };
  enum { NAME_COUNT = sizeof required / sizeof required[0] };
  char line[4096], *fields[64];
  size_t columns = readLine(file, line, sizeof line) == 1 ?
                   splitCsv(line, fields, sizeof fields / sizeof fields[0]) : 0;
  size_t index[NAME_COUNT];
  unsigned number = 1;
  int good = 1;
  for (size_t i = 0; i < NAME_COUNT; ++i) {
    index[i] = columns;
    for (size_t j = 0; j < columns; ++j) {
      if (strcmp(fields[j], required[i])) continue;
      if (index[i] != columns) good = 0;
      index[i] = j;
    }
    if (index[i] == columns) good = 0;
  }
  if (!good) fprintf(stderr, "%s: missing or duplicate required event columns\n", path);

  int status = 0;
  while (good && (status = readLine(file, line, sizeof line)) == 1) {
    ++number;
    TraceRow row;
    good = splitCsv(line, fields, sizeof fields / sizeof fields[0]) == columns &&
      fieldName(fields[index[0]], row.run, sizeof row.run) &&
      unsignedField(fields[index[1]], &row.tick) &&
      fieldName(fields[index[2]], row.phase, sizeof row.phase) &&
      fieldName(fields[index[3]], row.channel, sizeof row.channel) &&
      fieldName(fields[index[4]], row.event, sizeof row.event) &&
      unsignedField(fields[index[5]], &row.depth) &&
      unsignedField(fields[index[6]], &row.latency) &&
      unsignedField(fields[index[7]], &row.deadline) &&
      append(trace, row);
    if (!good) fprintf(stderr, "%s:%u: invalid event row or allocation failed\n", path, number);
  }
  if (status < 0) {
    fprintf(stderr, "%s:%u: unreadable or oversized record\n", path, number + 1);
    good = 0;
  }
  fclose(file);
  if (!good) traceFree(trace);
  return good;
}

void traceFree(Trace *trace) {
  free(trace->rows);
  *trace = (Trace){0};
}

static int validationError(const char *message) {
  fprintf(stderr, "Invalid trace: %s\n", message);
  return 0;
}

static int parseCounts(char *line, TraceCounts counts[TRACE_CHANNELS], unsigned *lost,
                       unsigned remaining[4]) {
  const char *const names[] = {
    "sent_tel", "processed_tel", "dropped_tel",
    "sent_cmd", "processed_cmd", "dropped_cmd",
    "sent_emg", "processed_emg", "dropped_emg", "dropped_log", "remaining"
  };
  unsigned *values[] = {
    &counts[0].sent, &counts[0].processed, &counts[0].dropped,
    &counts[1].sent, &counts[1].processed, &counts[1].dropped,
    &counts[2].sent, &counts[2].processed, &counts[2].dropped, lost
  };
  enum { COUNT_FIELDS = sizeof names / sizeof names[0] };
  unsigned seen = 0;
  for (char *pair = strtok(line + 7, " \t"); pair; pair = strtok(NULL, " \t")) {
    char *equals = strchr(pair, '=');
    if (!equals) return 0;
    *equals++ = '\0';
    unsigned index = 0;
    while (index < COUNT_FIELDS && strcmp(pair, names[index])) ++index;
    if (index == COUNT_FIELDS || (seen & (1u << index))) return 0;
    seen |= 1u << index;
    if (index + 1 < COUNT_FIELDS) {
      if (!unsignedField(equals, values[index])) return 0;
      continue;
    }
    for (unsigned i = 0; i < 4; ++i) {
      char *slash = strchr(equals, '/');
      if ((slash != NULL) != (i < 3)) return 0;
      if (slash) *slash = '\0';
      if (!unsignedField(equals, &remaining[i])) return 0;
      if (slash) equals = slash + 1;
    }
  }
  return seen == (1u << COUNT_FIELDS) - 1;
}

int traceValidate(const Trace *trace, const char *diagnostics, unsigned duration, TraceRun *result) {
  *result = (TraceRun){0};
  FILE *file = fopen(diagnostics, "r");
  if (!file) {
    perror(diagnostics);
    return 0;
  }
  char line[4096];
  unsigned lost = 0, remaining[4] = {0}, records = 0;
  int status, good = 1;
  while ((status = readLine(file, line, sizeof line)) == 1) {
    if (strncmp(line, "COUNTS ", 7)) continue;
    ++records;
    good = parseCounts(line, result->counts, &lost, remaining);
    if (!good) break;
  }
  fclose(file);
  if (!good || status < 0 || records != 1) return validationError("expected one complete COUNTS record");
  if (lost) return validationError("logger lost events");
  for (unsigned i = 0; i < 4; ++i)
    if (remaining[i]) return validationError("queues did not drain");

  TraceCounts observed[TRACE_CHANNELS] = {{0}};
  unsigned nextPhase = TRACE_ASCENT, finished = 0;
  for (size_t i = 0; i < trace->count; ++i) {
    const TraceRow *row = &trace->rows[i];
    if (strcmp(row->run, trace->rows[0].run)) return validationError("expected one run ID");
    int phase = tracePhase(row);
    if (phase < 0) return validationError("unknown mission phase");
    if (!strcmp(row->channel, "phase") && !strcmp(row->event, "transition")) {
      if (nextPhase >= TRACE_PHASES || (unsigned)phase != nextPhase ||
          row->tick <= result->transition[nextPhase - 1])
        return validationError("incorrect phase transition sequence");
      result->transition[nextPhase++] = row->tick;
    }
    if (!strcmp(row->channel, "mission") && !strcmp(row->event, "finished")) {
      if (phase != TRACE_ORBIT || nextPhase != TRACE_PHASES || row->tick < result->transition[TRACE_ORBIT])
        return validationError("mission completion preceded final phase");
      ++finished;
      result->finishTick = row->tick;
    }
    int channel = traceChannel(row);
    if (channel < 0 || !strcmp(row->channel, "monitor")) continue;
    if (traceProcessed(row)) {
      int miss = !strcmp(row->event, "deadline_miss");
      if (row->deadline != deadlines[channel] || (row->latency > row->deadline) != miss ||
          (!miss && strcmp(row->event, channel == TRACE_EMERGENCY ? "handled" : "completed")))
        return validationError("deadline classification mismatch");
      ++observed[channel].processed;
    }
    if (!strcmp(row->event, "dropped")) ++observed[channel].dropped;
  }

  if (nextPhase != TRACE_PHASES) return validationError("missing phase transition");
  if (finished != 1) return validationError("expected one mission completion");
  if (result->finishTick < duration * 1000u) return validationError("mission ended too early");
  for (unsigned i = 0; i < TRACE_CHANNELS; ++i) {
    if (!observed[i].processed || observed[i].processed != result->counts[i].processed ||
        observed[i].dropped != result->counts[i].dropped)
      return validationError("processed or dropped counters disagree with events");
    if (result->counts[i].sent != result->counts[i].processed)
      return validationError("accepted messages did not all complete");
  }
  return 1;
}

int traceWriteValidation(FILE *file, const Trace *trace, const TraceRun *run, const char *suite) {
  fprintf(file, "{\"run_id\":\"%s\",\"events\":%zu,\"status\":\"PASS\",\"counts\":{",
          trace->rows[0].run, trace->count);
  for (unsigned i = 0; i < TRACE_CHANNELS; ++i) {
    const char *suffix = suffixes[i];
    TraceCounts counts = run->counts[i];
    fprintf(file, "%s\"sent_%s\":\"%u\",\"processed_%s\":\"%u\",\"dropped_%s\":\"%u\"",
            i ? "," : "", suffix, counts.sent, suffix, counts.processed, suffix, counts.dropped);
  }
  fputs(",\"dropped_log\":\"0\",\"remaining\":\"0\"}", file);
  if (suite) fprintf(file, ",\"suite\":\"%s\"", suite);
  fputc('}', file);
  return !ferror(file);
}
