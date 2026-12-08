#ifndef SPACECRAFT_HOST_H
#define SPACECRAFT_HOST_H
#include <stddef.h>

#define PATH_CAP 4096

int hostExecutable(char out[PATH_CAP]);
int hostRun(const char *const args[], const char *output, const char *diagnostics,
            const char *directory, unsigned seconds);
int makeDirectories(const char *path);
int pathJoin(char out[PATH_CAP], const char *directory, const char *name);
int absolutePath(char out[PATH_CAP], const char *path);
int siblingSimulator(char out[PATH_CAP]);
#endif
