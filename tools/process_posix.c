#define _POSIX_C_SOURCE 200809L
#include "host.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

int hostExecutable(char out[PATH_CAP]) {
#ifdef __APPLE__
  uint32_t length = PATH_CAP;
  return _NSGetExecutablePath(out, &length) == 0;
#else
  ssize_t length = readlink("/proc/self/exe", out, PATH_CAP - 1);
  if (length < 0 || length >= PATH_CAP - 1) return 0;
  out[length] = '\0';
  return 1;
#endif
}

static int redirect(int descriptor, const char *path) {
  int file = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (file < 0) return 0;
  int okay = dup2(file, descriptor) >= 0;
  if (file != descriptor) close(file);
  return okay;
}

int hostRun(const char *const args[], const char *output, const char *diagnostics,
            const char *directory, unsigned seconds) {
  struct timespec started, now;
  if (clock_gettime(CLOCK_MONOTONIC, &started)) return -1;
  pid_t child = fork();
  if (child < 0) {
    perror("fork");
    return -1;
  }
  if (child == 0) {
    if (!redirect(STDERR_FILENO, diagnostics) || !redirect(STDOUT_FILENO, output) ||
        (directory && chdir(directory))) {
      perror("Child process setup");
      _exit(126);
    }
    execv(args[0], (char *const *)args);
    perror(args[0]);
    _exit(127);
  }
  int status;
  const struct timespec pause = {0, 20000000};
  for (;;) {
    pid_t result = waitpid(child, &status, WNOHANG);
    if (result == child) return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    if (result < 0 && errno != EINTR) {
      perror("waitpid");
      return -1;
    }
    if (clock_gettime(CLOCK_MONOTONIC, &now)) break;
    if (now.tv_sec - started.tv_sec > (time_t)seconds ||
        (now.tv_sec - started.tv_sec == (time_t)seconds && now.tv_nsec >= started.tv_nsec))
      break;
    nanosleep(&pause, NULL);
  }
  kill(child, SIGKILL);
  while (waitpid(child, &status, 0) < 0 && errno == EINTR) {}
  fprintf(stderr, "%s timed out after %u seconds\n", args[0], seconds);
  return -1;
}
