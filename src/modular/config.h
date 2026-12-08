#ifndef SPACECRAFT_CONFIG_H
#define SPACECRAFT_CONFIG_H
/* Immutable after app startup; parser returns 2 for invalid arguments. */
typedef enum { DYNAMIC, STATIC, EQUAL, INVERTED } Policy;
typedef struct {
  unsigned duration, depth, stress, emergencyInterval, serviceUs;
  char runId[48];
  Policy policy;
  const char *eventsPath;
} AppConfig;
const char *policyName(Policy policy);
int parseUnsigned(const char *text, unsigned min, unsigned max, unsigned *value);
void configUsage(const char *program);
void configDefaults(AppConfig *config);
int configParse(AppConfig *config, int argc, char **argv);
#endif
