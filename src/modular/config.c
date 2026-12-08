#include "config.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const policies[] = {"dynamic", "static", "equal", "inverted"};

const char *policyName(Policy policy) {
  return policies[policy];
}

void configDefaults(AppConfig *config) {
  *config = (AppConfig){
    .duration = 30, .depth = 16, .stress = 1, .emergencyInterval = 3000,
    .runId = "run1", .policy = DYNAMIC
  };
}

void configUsage(const char *program) {
  printf("Usage: %s [--duration 9..3600] [--policy dynamic|static|equal|inverted]\n"
         "  [--telemetry-queue 1..256] [--stress 1..1000] [--service-us 0..1000000]\n"
         "  [--emergency-interval 100..3000] [--run-id ID] [--events FILE]\n"
         "CSV events go to stdout or FILE. Final counts go to stderr.\n", program);
}

int parseUnsigned(const char *text, unsigned min, unsigned max, unsigned *value) {
  if (!*text || text[strspn(text, "0123456789")]) return 0;
  errno = 0;
  unsigned long number = strtoul(text, NULL, 10);
  if (errno || number < min || number > max) return 0;
  *value = (unsigned)number;
  return 1;
}

static int setPolicy(AppConfig *config, const char *value) {
  for (unsigned i = 0; i < sizeof policies / sizeof policies[0]; ++i) {
    if (!strcmp(value, policies[i])) {
      config->policy = (Policy)i;
      return 1;
    }
  }
  return 0;
}

int configParse(AppConfig *config, int argc, char **argv) {
  struct { const char *name; unsigned min, max, *field; } numeric[] = {
    {"--duration", 9, 3600, &config->duration},
    {"--telemetry-queue", 1, 256, &config->depth},
    {"--stress", 1, 1000, &config->stress},
    {"--service-us", 0, 1000000, &config->serviceUs},
    {"--emergency-interval", 100, 3000, &config->emergencyInterval}
  };
  for (int i = 1; i < argc; i += 2) {
    const char *option = argv[i];
    if (i + 1 == argc) {
      fprintf(stderr, "Missing value for %s\n", option);
      return 2;
    }
    const char *value = argv[i + 1];
    size_t field = 0;
    for (; field < sizeof numeric / sizeof numeric[0]; ++field)
      if (!strcmp(option, numeric[field].name)) break;

    if (field < sizeof numeric / sizeof numeric[0]) {
      if (parseUnsigned(value, numeric[field].min, numeric[field].max, numeric[field].field))
        continue;
    } else if (!strcmp(option, "--policy")) {
      if (setPolicy(config, value)) continue;
    } else if (!strcmp(option, "--run-id")) {
      size_t length = strspn(value, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-");
      if (length && length < sizeof config->runId && !value[length]) {
        memcpy(config->runId, value, length + 1);
        continue;
      }
    } else if (!strcmp(option, "--events") && *value) {
      config->eventsPath = value;
      continue;
    }
    fprintf(stderr, "Invalid option or value: %s %s\n", option, value);
    return 2;
  }
  return 0;
}
