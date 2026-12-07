#include "app_internal.h"
#include <string.h>

int main(int argc, char **argv) {
  if (argc == 2 && (!strcmp(argv[1], "--help") || !strcmp(argv[1], "-h"))) {
    configUsage(argv[0]);
    return 0;
  }
  configDefaults(&app.config);
  int result = configParse(&app.config, argc, argv);
  return result ? result : appRun();
}
