#ifndef SPACECRAFT_CONFIG_H
#define SPACECRAFT_CONFIG_H
/* Immutable after app startup; parser returns 2 for invalid arguments. */
typedef enum { DYNAMIC, STATIC, EQUAL, INVERTED } Policy;
typedef struct {
  unsigned duration, depth, stress, emergencyInterval, serviceUs;
  char runId[48];
  Policy policy;
} AppConfig;
void configDefaults(AppConfig *config);
int configParse(AppConfig *config, int argc, char **argv);
#endif
