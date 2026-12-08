#define _POSIX_C_SOURCE 200809L
#include "app_internal.h"

#ifdef _WIN32
static uint64_t fileTime(FILETIME time) {
  return ((uint64_t)time.dwHighDateTime << 32) | time.dwLowDateTime;
}

static uint64_t cpuNanoseconds(void) {
  FILETIME created, exited, kernel, user;
  if (!GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user)) {
    fprintf(stderr, "Cannot read Windows thread CPU time (%lu)\n", GetLastError());
    exit(2);
  }
  return (fileTime(kernel) + fileTime(user)) * 100;
}
#else
#include <time.h>

static uint64_t cpuNanoseconds(void) {
  struct timespec time;
  if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time)) {
    perror("Cannot read thread CPU time");
    exit(2);
  }
  return (uint64_t)time.tv_sec * 1000000000u + (uint64_t)time.tv_nsec;
}
#endif

void burn(unsigned units) {
  volatile uint32_t value = 1;
  for (unsigned i = 0; i < units * 1000u; ++i)
    value = (value ^ i) * 1664525u + 1013904223u;
}

void service(unsigned multiplier) {
  if (!app.config.serviceUs) return;
  const uint64_t started = cpuNanoseconds();
  const uint64_t target = (uint64_t)app.config.serviceUs * multiplier * 1000;
  do {
    burn(1);
  } while (cpuNanoseconds() - started < target);
}
