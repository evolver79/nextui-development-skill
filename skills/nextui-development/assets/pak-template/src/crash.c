#define _GNU_SOURCE
#include "crash.h"
#include <execinfo.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static const int sigs[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT};
enum { N = sizeof sigs / sizeof *sigs };
static struct sigaction before[N];
static char stack[65536];   // its own stack, so that running out of stack can be reported too

static void crashed(int sig, siginfo_t *info, void *context) {
  (void)context;
  char line[96]; void *calls[32];
  int n = snprintf(line, sizeof line, "CRASH: signal %d (%s) at address %p\n", sig, sig == SIGSEGV ? "SEGV" : sig == SIGABRT ? "ABRT" : sig == SIGBUS ? "BUS" : sig == SIGILL ? "ILL" : "FPE", info->si_addr);
  if (write(2, line, n) < 0) {}
  backtrace_symbols_fd(calls, backtrace(calls, 32), 2);
  // then whatever was there before: SDL's, which gives the console back, and the end of the program
  for (int i = 0; i < N; i++) if (sigs[i] == sig) sigaction(sig, &before[i], NULL);
  raise(sig);
}

void crash_init(void) {
  void *warm[1]; backtrace(warm, 1);   // loads libgcc_s now: not safe to do inside a crash
  stack_t s = {.ss_sp = stack, .ss_size = sizeof stack}; sigaltstack(&s, NULL);
  struct sigaction a; memset(&a, 0, sizeof a);
  a.sa_sigaction = crashed; a.sa_flags = SA_SIGINFO | SA_ONSTACK;
  for (int i = 0; i < N; i++) sigaction(sigs[i], &a, &before[i]);
}
