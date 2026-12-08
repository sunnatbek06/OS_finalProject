#include "host.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <stdlib.h>
#define createDirectory(path) _mkdir(path)
#else
#include <unistd.h>
#define createDirectory(path) mkdir(path, 0777)
#endif

int pathJoin(char out[PATH_CAP], const char *directory, const char *name) {
  int count = snprintf(out, PATH_CAP, "%s/%s", directory, name);
  if (count >= 0 && count < PATH_CAP) return 1;
  fputs("Path is too long\n", stderr);
  return 0;
}

int absolutePath(char out[PATH_CAP], const char *path) {
#ifdef _WIN32
  if (_fullpath(out, path, PATH_CAP)) return 1;
#else
  if (*path == '/') {
    if (strlen(path) < PATH_CAP) {
      strcpy(out, path);
      return 1;
    }
  } else {
    char cwd[PATH_CAP];
    if (getcwd(cwd, sizeof cwd)) return pathJoin(out, cwd, path);
  }
#endif
  fprintf(stderr, "Cannot resolve path: %s\n", path);
  return 0;
}

static int ensureDirectory(const char *path) {
  if (createDirectory(path) == 0) return 1;
  if (errno == EEXIST) {
#ifdef _WIN32
    struct _stat info;
    if (!_stat(path, &info) && (info.st_mode & _S_IFMT) == _S_IFDIR) return 1;
#else
    struct stat info;
    if (!stat(path, &info) && S_ISDIR(info.st_mode)) return 1;
#endif
  }
  perror(path);
  return 0;
}

int makeDirectories(const char *path) {
  char buffer[PATH_CAP];
  if (!absolutePath(buffer, path)) return 0;
#ifdef _WIN32
  for (char *p = buffer; *p; ++p) if (*p == '\\') *p = '/';
#endif
  char *start = buffer + 1;
#ifdef _WIN32
  if (buffer[1] == ':') start = buffer + 3;
  else if (buffer[0] == '/' && buffer[1] == '/') {
    char *server = strchr(buffer + 2, '/');
    char *share = server ? strchr(server + 1, '/') : NULL;
    if (!share) return ensureDirectory(buffer);
    start = share + 1;
  }
#endif
  for (char *p = start; *p; ++p) {
    if (*p != '/' || p[-1] == '/') continue;
    *p = '\0';
    int created = ensureDirectory(buffer);
    *p = '/';
    if (!created) return 0;
  }
  return ensureDirectory(buffer);
}

int siblingSimulator(char out[PATH_CAP]) {
  char path[PATH_CAP];
  if (!hostExecutable(path)) return 0;
  char *slash = strrchr(path, '/');
#ifdef _WIN32
  char *backslash = strrchr(path, '\\');
  if (backslash && (!slash || backslash > slash)) slash = backslash;
  const char *name = "spacecraft_sim.exe";
#else
  const char *name = "spacecraft_sim";
#endif
  if (!slash) return 0;
  *slash = '\0';
  return pathJoin(out, path, name);
}
