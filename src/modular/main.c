#include "app_internal.h"

int main(int argc, char **argv) {
  configDefaults(&app.config);
  int result = configParse(&app.config, argc, argv);
  if(result != 0) return result;
  return appRun();
}
