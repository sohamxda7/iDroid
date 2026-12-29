// SPDX-License-Identifier: GPL-3.0-or-later
// What the power HAL leaves on a thread after a performance hint session stops reporting.
// Run as an app that is in front (run-as PACKAGE ./hint_cap): sessions of others are paused.
// Each case: 1.5 s of 120 Hz frames that finish well inside their target, then the case's action, then
// 3 s without a report. Prints the reporting thread's scheduler clamps as they change.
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
  const int64_t target = 6250000, work = (argc > 1 ? atoi(argv[1]) : 2000) * 1000LL;  // work of a frame, us
  void* lib = dlopen("libandroid.so", RTLD_NOW);
  get_t get = (get_t)dlsym(lib, "APerformanceHint_getManager");
  create_t create = (create_t)dlsym(lib, "APerformanceHint_createSession");
  dur_t report = (dur_t)dlsym(lib, "APerformanceHint_reportActualWorkDuration");
  close_t end = (close_t)dlsym(lib, "APerformanceHint_closeSession");
  note_t increase = (note_t)dlsym(lib, "APerformanceHint_notifyWorkloadIncrease");
  note_t reset = (note_t)dlsym(lib, "APerformanceHint_notifyWorkloadReset");
  void* mgr = get ? get() : NULL;
  if (!mgr) { puts("no hint manager"); return 1; }
  printf("work %lld us of a %lld us target; notifyWorkloadIncrease %s, Reset %s\n", (long long)work / 1000,
         (long long)target / 1000, increase ? "yes" : "no", reset ? "yes" : "no");
  const char* names[] = {"nothing", "one report of the target", "one report of twice the target", "workload reset",
                         "workload increase", "close the session"};
  const int32_t tid = (int32_t)syscall(SYS_gettid);
  for (int c = 0; c < 6; c++) {
    void* s = create(mgr, &tid, 1, target);
    if (!s) { puts("session refused"); return 1; }
    int lo, hi, plo = -2, phi = -2; int64_t t0 = now();
    printf("== %s\n  frames:", names[c]);
    while (now() - t0 < 1500000000LL) {
      const int64_t f = now(); spin(work); report(s, now() - f);
      clamps(&lo, &hi); if (abs(hi - phi) > 40 || abs(lo - plo) > 40) { printf(" +%lld:%d-%d", (long long)(now() - t0) / 1000000, lo, hi); plo = lo; phi = hi; }
      const int64_t left = f + 8333333 - now(); if (left > 0) usleep(left / 1000);
    }
    int rc = 0;
    if (c == 1) rc = report(s, target);
    if (c == 2) rc = report(s, target * 2);
    if (c == 3) rc = reset ? reset(s, true, false, "probe") : -1;
    if (c == 4) rc = increase ? increase(s, true, false, "probe") : -1;
    if (c == 5) { end(s); s = NULL; }
    printf("\n  after (returned %d):", rc); t0 = now(); plo = phi = -2;
    while (now() - t0 < 3000000000LL) {
      clamps(&lo, &hi); if (hi != phi || lo != plo) { printf(" +%lld:%d-%d", (long long)(now() - t0) / 1000000, lo, hi); plo = lo; phi = hi; }
      usleep(5000);
    }
    puts(""); fflush(stdout);
    if (s) end(s);
    usleep(300000);
  }
}
