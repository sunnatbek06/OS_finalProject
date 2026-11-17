#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

void configDefaults(AppConfig *config) {
  *config = (AppConfig){ .duration=30, .depth=16, .stress=1,
    .emergencyInterval=3000, .serviceUs=0, .runId="run1", .policy=DYNAMIC };
}

static unsigned number(const char *s, unsigned min, unsigned max, int *invalid) {
  char *end = NULL;
  errno = 0;
  unsigned long v = strtoul(s, &end, 10);
  if(errno || s == end || *end != '\0' || v < min || v > max) {
    fprintf(stderr, "Invalid numeric option: %s\n", s); *invalid = 1; return 0;
  }
  return (unsigned)v;
}

int configParse(AppConfig *config, int argc, char **argv) {
  int invalid = 0;
  for(int i = 1; i < argc; ++i) {
    if(!strcmp(argv[i], "--policy") && i + 1 < argc) {
      const char *p = argv[++i];
      if(!strcmp(p, "dynamic")) config->policy = DYNAMIC;
      else if(!strcmp(p, "static")) config->policy = STATIC;
      else if(!strcmp(p, "equal")) config->policy = EQUAL;
      else if(!strcmp(p, "inverted")) config->policy = INVERTED;
      else { fprintf(stderr, "Unknown policy: %s\n", p); return 2; }
    } else if(!strcmp(argv[i], "--duration") && i + 1 < argc)
      config->duration = number(argv[++i], 9, 3600, &invalid);
    else if(!strcmp(argv[i], "--telemetry-queue") && i + 1 < argc)
      config->depth = number(argv[++i], 1, 256, &invalid);
    else if(!strcmp(argv[i], "--stress") && i + 1 < argc)
      config->stress = number(argv[++i], 1, 1000, &invalid);
    else if(!strcmp(argv[i], "--service-us") && i + 1 < argc)
      config->serviceUs = number(argv[++i], 0, 1000000, &invalid);
    else if(!strcmp(argv[i], "--emergency-interval") && i + 1 < argc)
      config->emergencyInterval = number(argv[++i], 100, 3000, &invalid);
    else if(!strcmp(argv[i], "--run-id") && i + 1 < argc) {
      const char *id = argv[++i];
      if(!*id || strlen(id) >= sizeof(config->runId) ||
         strspn(id, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != strlen(id)) {
        fputs("Run ID must contain only letters, digits, underscore or dash\n", stderr); return 2;
      }
      strcpy(config->runId, id);
    } else {
      fprintf(stderr, "Unknown or incomplete option: %s\n", argv[i]); return 2;
    }
  }
  return invalid ? 2 : 0;
}
