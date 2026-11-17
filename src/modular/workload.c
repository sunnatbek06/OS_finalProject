/* Optional service measures thread CPU time, excluding suspension. It
 * does not turn scheduler ticks into calibrated wall-clock milliseconds. */
#define _POSIX_C_SOURCE 200809L
#include "app_internal.h"
#include <time.h>

void burn(unsigned units) {
  volatile uint32_t x = 1;
  for(unsigned i = 0; i < units * 1000u; i++) x = (x ^ i) * 1664525u + 1013904223u;
  (void)x;
}

void service(unsigned multiplier) {
  if(!app.config.serviceUs) return;
  struct timespec start, now;
  if(clock_gettime(CLOCK_THREAD_CPUTIME_ID, &start)) { perror("clock_gettime"); exit(2); }
  int64_t target = (int64_t)app.config.serviceUs * multiplier * 1000;
  do {
    burn(1);
    if(clock_gettime(CLOCK_THREAD_CPUTIME_ID, &now)) { perror("clock_gettime"); exit(2); }
  } while(((int64_t)now.tv_sec - start.tv_sec) * 1000000000LL + now.tv_nsec - start.tv_nsec < target);
}
