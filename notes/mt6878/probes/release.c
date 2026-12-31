// SPDX-License-Identifier: GPL-3.0-or-later
// release: what lifts the limit (uclamp.max) a power service leaves on a hint session's threads after their last frame, and at what floor
// (uclamp.min). Per way: 0.65 s of short frames, a pause of 250 ms, the call, then the lowest limit and the highest floor of 20 threads over
// the next second and a half. Run as an app that is in front (run-as PACKAGE ./release).
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
enum { N = 20 };
struct attr { uint32_t size, policy; uint64_t flags; int32_t nice; uint32_t prio; uint64_t rt, dl, per; uint32_t umin, umax; };
static int64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000LL + t.tv_nsec; }
static struct attr of(int tid) { struct attr a = {0}; syscall(SYS_sched_getattr, tid, &a, sizeof a, 0); return a; }
static void* (*create)(void*, const int32_t*, size_t, int64_t);
static int (*report)(void*, int64_t);
static void (*end)(void*);
static int (*set)(void*, const pid_t*, size_t);
static int32_t t[2 * N], spare;
static int (*retarget)(void*, int64_t);
static int (*reset)(void*, _Bool, _Bool, const char*), (*increase)(void*, _Bool, _Bool, const char*), (*spike)(void*, _Bool, _Bool, const char*);
static int (*efficient)(void*, _Bool);
static const int64_t kTarget = 12500000;
static void* idle(void* p) { *(int32_t*)p = syscall(SYS_gettid); for (;;) { int64_t f = now(); while (now() - f < 100000) {} usleep(16000); } return 0; }
static void* asleep(void* p) { *(int32_t*)p = syscall(SYS_gettid); for (;;) sleep(100); return 0; }
static void sample(void) { int lo = 1024, hi = 0; for (int i = 0; i < N; i++) { struct attr a = of(t[i]); if ((int)a.umax < lo) lo = a.umax; if ((int)a.umin > hi) hi = a.umin; } printf(" %4d/%-4d", hi, lo); }
int main(void) {
  void* l = dlopen("libandroid.so", RTLD_NOW); void* (*get)(void) = dlsym(l, "APerformanceHint_getManager");
  create = dlsym(l, "APerformanceHint_createSession"); report = dlsym(l, "APerformanceHint_reportActualWorkDuration");
  end = dlsym(l, "APerformanceHint_closeSession"); set = dlsym(l, "APerformanceHint_setThreads"); retarget = dlsym(l, "APerformanceHint_updateTargetWorkDuration");
  reset = dlsym(l, "APerformanceHint_notifyWorkloadReset"); increase = dlsym(l, "APerformanceHint_notifyWorkloadIncrease"); spike = dlsym(l, "APerformanceHint_notifyWorkloadSpike");
  efficient = dlsym(l, "APerformanceHint_setPreferPowerEfficiency");
  pthread_t p; for (int i = 0; i < N; i++) pthread_create(&p, 0, idle, &t[i]); pthread_create(&p, 0, asleep, &spare); usleep(50000);
  void* a = create(get(), t, N, kTarget); const int64_t T = kTarget;
  static const char* const ways[] = {"nothing", "notifyWorkloadReset cpu", "notifyWorkloadReset cpu+gpu", "notifyWorkloadIncrease", "notifyWorkloadSpike", "one thread, report, 20 ms, all", "one thread, 20 ms, all",
    "one thread, report, no return", "report 1.1 targets", "report 1.5 targets", "report 2 targets", "report 3 targets", "report 4 targets", "report 4, then 0.5", "report 4, then 0.9 x3", "target 1 ms and back", "target 1 s, report, back", "prefer efficiency on, off", 0};
  printf("%-32s %6s  floor/limit before, then after 5, 20, 100, 300, 700, 1200 ms\n", "", "call"); int rc;
  for (int w = 0; ways[w]; w++) {
    for (int i = 0; i < 40; i++) { int64_t f = now(); while (now() - f < 3000000) {} report(a, now() - f); usleep(13000); }
    usleep(250000); printf("%-32s", ways[w]); fflush(stdout); struct attr z = of(t[0]); int64_t s = now(); rc = 0;
    switch (w) {
      case 1: rc = reset ? reset(a, 1, 0, "p") : -1; break; case 2: rc = reset ? reset(a, 1, 1, "p") : -1; break; case 3: rc = increase ? increase(a, 1, 1, "p") : -1; break; case 4: rc = spike ? spike(a, 1, 1, "p") : -1; break;
      case 5: rc = set(a, &spare, 1); report(a, 3000000); usleep(20000); rc |= set(a, t, N); break; case 6: rc = set(a, &spare, 1); usleep(20000); rc |= set(a, t, N); break; case 7: rc = set(a, &spare, 1); report(a, 3000000); break;
      case 8: rc = report(a, T * 11 / 10); break; case 9: rc = report(a, T * 3 / 2); break; case 10: rc = report(a, T * 2); break; case 11: rc = report(a, T * 3); break; case 12: rc = report(a, T * 4); break;
      case 13: rc = report(a, T * 4); usleep(8000); report(a, T / 2); break; case 14: rc = report(a, T * 4); for (int i = 0; i < 3; i++) { usleep(8000); report(a, T * 9 / 10); } break;
      case 15: rc = retarget(a, 1000000); usleep(5000); rc |= retarget(a, T); break; case 16: rc = retarget(a, 1000000000); report(a, 3000000); usleep(5000); rc |= retarget(a, T); break;
      case 17: rc = efficient ? efficient(a, 1) : -1; usleep(5000); if (efficient) rc |= efficient(a, 0); break;
    }
    printf(" %4.1f ms  %4u/%-4u |", (now() - s) / 1e6, z.umin, z.umax); s = now();
    static const int at[] = {5, 20, 100, 300, 700, 1200}; for (int i = 0; i < 6; i++) { int64_t d = at[i] * 1000000LL - (now() - s); if (d > 0) usleep(d / 1000); sample(); } puts(rc ? "  (refused)" : ""); fflush(stdout);
    if (w == 7) set(a, t, N); usleep(300000);
  }
  end(a);
}
