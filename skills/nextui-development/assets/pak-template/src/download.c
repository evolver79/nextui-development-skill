#include "download.h"
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static pid_t child;
static char target[512], part[520], head[520], error[64];

int download_start(const char *url, const char *path) {
  if (child || snprintf(target, sizeof target, "%s", path) >= (int)sizeof target) return 1;
  snprintf(part, sizeof part, "%s.part", path); snprintf(head, sizeof head, "%s.head", path); unlink(part); unlink(head);
  // TrimUI's curl doesn't find the device's certificates by itself. Never -k: that's the same as no HTTPS
  if (!access("/etc/ssl/certs/ca-certificates.crt", R_OK)) setenv("CURL_CA_BUNDLE", "/etc/ssl/certs/ca-certificates.crt", 0);
  pid_t parent = getpid(); child = fork();
  if (child < 0) { child = 0; return 1; }
  if (!child) {
    prctl(PR_SET_PDEATHSIG, SIGKILL); if (getppid() != parent) _exit(127);   // ends with the pak, also when that crashes
    // No -f: older curls then don't say which error it was. Gives up after 15 s without a connection, or 20 s with nothing arriving
    execlp("curl", "curl", "-sSL", "--connect-timeout", "15", "--speed-limit", "1", "--speed-time", "20", "-D", head, "-o", part, "--url", url, (char *)NULL);
    _exit(127);
  }
  return 0;
}

static long long length(void) {   // Content-Length of the last answer: the ones before it are redirects
  char line[1024]; long long n = 0; FILE *f = fopen(head, "r"); if (!f) return 0;
  while (fgets(line, sizeof line, f)) { if (!strncmp(line, "HTTP/", 5)) n = 0; else if (!strncasecmp(line, "content-length:", 15)) n = atoll(line + 15); }
  fclose(f); return n;
}

static int answer(void) {   // the last HTTP status: 200, 404...
  char line[1024]; int n = 0; FILE *f = fopen(head, "r"); if (!f) return 0;
  while (fgets(line, sizeof line, f)) if (!strncmp(line, "HTTP/", 5)) sscanf(line, "%*s %d", &n);
  fclose(f); return n;
}

int download_poll(long long *got, long long *total) {
  if (!child) return DL_NONE;
  struct stat s; int status; *total = length(); *got = stat(part, &s) ? 0 : s.st_size;
  if (waitpid(child, &status, WNOHANG) != child) return DL_RUNNING;
  int http = answer(); child = 0; unlink(head);
  int code = WIFEXITED(status) ? WEXITSTATUS(status) : -1; const char *why = NULL;
  if (code == 0 && http >= 400) code = 22;   // what came is an error page, not the file
  switch (code) {   // curl's exit codes. curl itself checks that all of Content-Length arrived (18)
    case 0: { int fd = open(part, O_RDONLY); if (fd >= 0) { fsync(fd); close(fd); } if (!rename(part, target)) return DL_DONE; why = "Could not save the file"; break; }
    case 28: if (*got) { why = "The connection was lost"; break; }   // too slow; before anything came it never got through
    /* fall through */
    case 5: case 6: case 7: why = "No connection. Is Wi-Fi on?"; break;
    case 18: case 52: case 55: case 56: why = "The connection was lost"; break;
    case 22:
      if (http == 404 || http == 410) why = "The server doesn't have it";
      else if (http == 401 || http == 403 || http == 429) why = "The server said no. Try again later";
      else snprintf(error, sizeof error, "The server has a problem (%d)", http);
      break;
    case 23: why = "Could not save: is the card full?"; break;
    case 35: case 51: case 60: case 77: why = "No secure connection. Is the clock right?"; break;
    case 127: why = "This device has no curl"; break;
    default: snprintf(error, sizeof error, "Download failed (curl %d)", code);
  }
  if (why) snprintf(error, sizeof error, "%s", why);
  fprintf(stderr, "download: curl ended with %d: %s\n", code, error);   // not the address: logs get shared
  unlink(part); return DL_FAILED;
}

const char *download_error(void) { return error; }

void download_cancel(void) {
  if (!child) return;
  kill(child, SIGKILL); waitpid(child, NULL, 0); child = 0; unlink(part); unlink(head);
}
