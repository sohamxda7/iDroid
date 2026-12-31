// SPDX-License-Identifier: GPL-3.0-or-later
// renew_many [TIMES]: how often a session of 31 threads can be made anew before the power service stops acting on its threads. Run as an app
// that is in front (run-as PACKAGE ./renew_many). After each: 0.25 s of 60 Hz frames far inside
// the target, then the threads' own scheduler limits (uclamp.max): a working session on MediaTek's service leaves them low, 1024 is none.
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
struct attr { uint32_t size, policy; uint64_t flags; int32_t nice; uint32_t prio; uint64_t rt, dl, per; uint32_t umin, umax; };
static int64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000LL + t.tv_nsec; }
static int umax(int tid) { struct attr a = {0}; return syscall(SYS_sched_getattr, tid, &a, sizeof a, 0) ? -1 : (int)a.umax; }
static void* (*create)(void*, const int32_t*, size_t, int64_t);
static int (*report)(void*, int64_t);
static void (*end)(void*);
static int (*set)(void*, const pid_t*, size_t);
static void* mgr;
static int32_t t[31];
static const int64_t kTarget = 12500000;
static void* idle(void* p) { *(int32_t*)p = syscall(SYS_gettid); for (;;) { int64_t f = now(); while (now() - f < 200000) {} usleep(16000); } return 0; }
static void frames(const char* what, void* s, void* o) {
  int rc = 0;
  for (int i = 0; i < 15; i++) { int64_t f = now(); while (now() - f < 4000000) {} rc |= report(s, now() - f); if (o) rc |= report(o, 4000000); usleep(12000); }
  int held = 0, lowest = 1024; for (int i = 0; i < 31; i++) { int u = umax(t[i]); held += u < 1024; if (u >= 0 && u < lowest) lowest = u; }
  printf("%s %d of 31 limited, lowest %d%s | ", what, held, lowest, rc ? ", a report failed" : ""); fflush(stdout);
}
int main(int c, char** v) {
  void* l = dlopen("libandroid.so", RTLD_NOW);
  void* (*get)(void) = dlsym(l, "APerformanceHint_getManager");
  create = dlsym(l, "APerformanceHint_createSession"); report = dlsym(l, "APerformanceHint_reportActualWorkDuration");
  end = dlsym(l, "APerformanceHint_closeSession"); set = dlsym(l, "APerformanceHint_setThreads"); mgr = get();
  t[0] = syscall(SYS_gettid); pthread_t p; for (int i = 1; i < 31; i++) pthread_create(&p, 0, idle, &t[i]); usleep(50000);
  const int times = c > 1 ? atoi(v[1]) : 60; char w[32];
  void* s = create(mgr, t, 31, kTarget); frames("first:", s, 0);
  for (int k = 1; k <= times; k++) {
    void* n = create(mgr, t, 31, kTarget); if (!n) { printf("\nrefused at %d", k); break; }
    end(s); s = n; snprintf(w, sizeof w, "%s%d:", k % 5 == 1 ? "\n" : "", k); frames(w, s, 0);
  }
  end(s); usleep(500000); puts(""); s = create(mgr, t, 31, kTarget); frames("half a second after closing all, a new one:", s, 0); end(s); puts("");
}
