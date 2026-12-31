// SPDX-License-Identifier: GPL-3.0-or-later
// hint_lift [WORK_US]: which call lifts the limit a performance hint session leaves on a thread (see hint_cap.c).
// Run as an app that is in front (run-as PACKAGE ./hint_lift): sessions of others are paused.
// Each case: 1.5 s of 60 Hz frames that finish well inside 12.5 ms, 250 ms without one, the case's action, then
// 2.5 s without a report. Prints the reporting thread's scheduler clamps as they change, and what the action took.
#include <dlfcn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
typedef void* (*get_t)(void);
typedef void* (*create_t)(void*, const int32_t*, size_t, int64_t);
typedef int (*dur_t)(void*, int64_t);
typedef void (*close_t)(void*);
typedef int (*note_t)(void*, bool, bool, const char*);
static int64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000LL + t.tv_nsec; }
static void spin(int64_t ns) { for (int64_t e = now() + ns; now() < e;) {} }
static void clamps(int* lo, int* hi) {
  static char b[16384]; *lo = *hi = -1;
  FILE* f = fopen("/proc/self/sched", "re"); if (!f) return;
  b[fread(b, 1, sizeof b - 1, f)] = 0; fclose(f);
  char* p = strstr(b, "effective uclamp.min"); if (p) *lo = atoi(strchr(p, ':') + 1);
  p = strstr(b, "effective uclamp.max"); if (p) *hi = atoi(strchr(p, ':') + 1);
}
int main(int argc, char** argv) {
  const int64_t target = 12500000, work = (argc > 1 ? atoi(argv[1]) : 4000) * 1000LL;  // work of a frame, us
  void* lib = dlopen("libandroid.so", RTLD_NOW);
  get_t get = (get_t)dlsym(lib, "APerformanceHint_getManager");
  create_t create = (create_t)dlsym(lib, "APerformanceHint_createSession");
  dur_t report = (dur_t)dlsym(lib, "APerformanceHint_reportActualWorkDuration");
  int (*set)(void*, const pid_t*, size_t) = (int (*)(void*, const pid_t*, size_t))dlsym(lib, "APerformanceHint_setThreads");
  close_t end = (close_t)dlsym(lib, "APerformanceHint_closeSession");
  void* mgr = get ? get() : NULL;
  if (!mgr) { puts("no hint manager"); return 1; }
  printf("work %lld us of a %lld us target\n", (long long)work / 1000, (long long)target / 1000);
  const char* names[] = {"nothing", "one report of 4 targets", "one report of 16 targets", "setThreads with the same thread",
                         "a new session, then close the old", "close the session"};
  const int32_t tid = (int32_t)syscall(SYS_gettid);
  for (int c = 0; c < 6; c++) {
    void* s = create(mgr, &tid, 1, target);
    if (!s) { puts("session refused"); return 1; }
    int lo, hi, plo = -2, phi = -2; int64_t t0 = now();
    printf("== %s\n  frames:", names[c]);
    while (now() - t0 < 1500000000LL) {
      const int64_t f = now(); spin(work); report(s, now() - f);
      clamps(&lo, &hi); if (abs(hi - phi) > 40 || abs(lo - plo) > 40) { printf(" +%lld:%d-%d", (long long)(now() - t0) / 1000000, lo, hi); plo = lo; phi = hi; }
      const int64_t left = f + 16666667 - now(); if (left > 0) usleep(left / 1000);
    }
    usleep(250000); clamps(&lo, &hi); printf(" | 250 ms later:%d-%d", lo, hi);
    int rc = 0; const int64_t a0 = now();
    if (c == 1) rc = report(s, target * 4);
    if (c == 2) rc = report(s, target * 16);
    if (c == 3) rc = set ? set(s, &tid, 1) : -1;
    if (c == 4) { void* n = create(mgr, &tid, 1, target); if (n) { end(s); s = n; } else rc = -1; }
    if (c == 5) { end(s); s = NULL; }
    const int64_t took = now() - a0;
    printf("\n  after (returned %d, took %lld us):", rc, (long long)took / 1000); t0 = now(); plo = phi = -2;
    while (now() - t0 < 2500000000LL) {
      clamps(&lo, &hi); if (hi != phi || lo != plo) { printf(" +%lld:%d-%d", (long long)(now() - t0) / 1000000, lo, hi); plo = lo; phi = hi; }
      usleep(5000);
    }
    puts(""); fflush(stdout);
    if (s) end(s);
    usleep(300000);
  }
}
