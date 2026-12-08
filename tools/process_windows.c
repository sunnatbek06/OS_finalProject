#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "host.h"
#include <stdio.h>

int hostExecutable(char out[PATH_CAP]) {
  DWORD length = GetModuleFileNameA(NULL, out, PATH_CAP);
  return length > 0 && length < PATH_CAP;
}

/* Quote each argument using the Windows C runtime's backslash and quote rules. */
static int appendCharacter(char **out, char *limit, char value) {
  if (*out == limit) return 0;
  *(*out)++ = value;
  return 1;
}

static int quoteArgument(char **out, char *limit, const char *arg) {
  if (!appendCharacter(out, limit, '"')) return 0;
  for (;;) {
    size_t slashes = 0;
    while (*arg == '\\') {
      ++slashes;
      ++arg;
    }
    if (*arg == '"' || !*arg) slashes *= 2;
    if (*arg == '"') ++slashes;
    for (size_t i = 0; i < slashes; ++i)
      if (!appendCharacter(out, limit, '\\')) return 0;
    if (!*arg) break;
    if (!appendCharacter(out, limit, *arg++)) return 0;
  }
  return appendCharacter(out, limit, '"');
}

int hostRun(const char *const args[], const char *output, const char *diagnostics,
            const char *directory, unsigned seconds) {
  char command[32767], *end = command, *limit = command + sizeof command - 1;
  for (size_t i = 0; args[i]; ++i) {
    if ((i && !appendCharacter(&end, limit, ' ')) || !quoteArgument(&end, limit, args[i])) {
      fputs("Windows command line is too long\n", stderr);
      return -1;
    }
  }
  *end = '\0';

  SECURITY_ATTRIBUTES security = {sizeof security, NULL, TRUE};
  STARTUPINFOA startup = {0};
  startup.cb = sizeof startup;
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdInput = CreateFileA("NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                  &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
  startup.hStdError = CreateFileA(diagnostics, GENERIC_WRITE, FILE_SHARE_READ, &security,
                                  CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  startup.hStdOutput = CreateFileA(output, GENERIC_WRITE, FILE_SHARE_READ, &security,
                                   CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
  PROCESS_INFORMATION process = {0};
  int launched = startup.hStdInput != INVALID_HANDLE_VALUE &&
                 startup.hStdError != INVALID_HANDLE_VALUE &&
                 startup.hStdOutput != INVALID_HANDLE_VALUE &&
                 CreateProcessA(args[0], command, NULL, NULL, TRUE, 0, NULL, directory,
                                &startup, &process);
  DWORD error = GetLastError();
  if (startup.hStdInput != INVALID_HANDLE_VALUE) CloseHandle(startup.hStdInput);
  if (startup.hStdError != INVALID_HANDLE_VALUE) CloseHandle(startup.hStdError);
  if (startup.hStdOutput != INVALID_HANDLE_VALUE) CloseHandle(startup.hStdOutput);
  if (!launched) {
    fprintf(stderr, "Cannot launch %s (Windows error %lu)\n", args[0], error);
    return -1;
  }
  CloseHandle(process.hThread);
  DWORD status = WaitForSingleObject(process.hProcess, seconds * 1000);
  DWORD code = 0;
  int result = -1;
  if (status == WAIT_OBJECT_0 && GetExitCodeProcess(process.hProcess, &code)) {
    result = code < 256 ? (int)code : -1;
  } else {
    TerminateProcess(process.hProcess, 1);
    WaitForSingleObject(process.hProcess, INFINITE);
    fprintf(stderr, "%s did not finish successfully within %u seconds\n", args[0], seconds);
  }
  CloseHandle(process.hProcess);
  return result;
}
