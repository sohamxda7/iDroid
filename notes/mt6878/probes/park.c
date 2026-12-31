// SPDX-License-Identifier: GPL-3.0-or-later
// park [ROUNDS [WAIT_US]]: whether a hint session's threads lose the limit (uclamp.max) and floor (uclamp.min) a power service left on them when
// the session's list is set to one idle thread, a short frame is reported for it, and the list is set back WAIT_US later
// (APerformanceHint_setThreads), and whether the session still works after many rounds.
// Two sessions of 20 threads in one process, as iDroid's GPU host has. Run as an app that is in front (run-as PACKAGE ./park).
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
static int wait_us;
static const int64_t kTarget = 12500000;
static void* idle(void* p) { *(int32_t*)p = syscall(SYS_gettid); for (;;) { int64_t f = now(); while (now() - f < 100000) {} usleep(16000); } return 0; }
static void* asleep(void* p) { *(int32_t*)p = syscall(SYS_gettid); for (;;) sleep(100); return 0; }
static int limited(int s, int* lowest, int* floors) {
  int n = 0; *lowest = 1024; *floors = 0;
  for (int i = s * N; i < (s + 1) * N; i++) { struct attr a = of(t[i]); n += a.umax < 1024; *floors += a.umin > 0; if ((int)a.umax < *lowest) *lowest = a.umax; }
  return n;
}
static void say(const char* what) {
  int l0, f0, l1, f1, a = limited(0, &l0, &f0), b = limited(1, &l1, &f1);
  printf("  %-34s limited %2d and %2d of %d (lowest %4d, %4d), with a floor %2d and %2d; the spare %d\n", what, a, b, N, l0, l1, f0, f1, of(spare).umax); fflush(stdout);
}
static void frames(void* a, void* b, int n) { for (int i = 0; i < n; i++) { int64_t f = now(); while (now() - f < 3000000) {} int64_t d = now() - f; report(a, d); report(b, d); usleep(13000); } }
static int park(void* x, int32_t* ids) { int rc = set(x, &spare, 1); report(x, 3000000); if (wait_us) usleep(wait_us); return rc | set(x, ids, N); }
int main(int c, char** v) {
  wait_us = c > 2 ? atoi(v[2]) : 0;
  const int rounds = c > 1 ? atoi(v[1]) : 40;
  void* l = dlopen("libandroid.so", RTLD_NOW); void* (*get)(void) = dlsym(l, "APerformanceHint_getManager");
  create = dlsym(l, "APerformanceHint_createSession"); report = dlsym(l, "APerformanceHint_reportActualWorkDuration");
  end = dlsym(l, "APerformanceHint_closeSession"); set = dlsym(l, "APerformanceHint_setThreads");
  void* mgr = get(); pthread_t p; for (int i = 0; i < 2 * N; i++) pthread_create(&p, 0, idle, &t[i]); pthread_create(&p, 0, asleep, &spare); usleep(50000);
  void *a = create(mgr, t, N, kTarget), *b = create(mgr, t + N, N, kTarget);
  frames(a, b, 40); say("after frames"); usleep(250000); say("250 ms later");
  int64_t s = now(); int r = park(a, t); printf("  parked and back (%d) in %.1f ms\n", r, (now() - s) / 1e6); say("the first at once"); usleep(20000); say("20 ms later");
  park(b, t + N); say("the second too"); usleep(20000); say("20 ms later"); usleep(700000); say("0.7 s later");
  frames(a, b, 40); say("after frames again");
  int dead = 0, stuck = 0; double worst = 0;
  for (int k = 0; k < rounds; k++) {
    int x, y; usleep(100000); s = now(); park(a, t); park(b, t + N); double ms = (now() - s) / 1e6; if (ms > worst) worst = ms; usleep(20000);
    stuck += limited(0, &x, &y) + limited(1, &x, &y) > 0; frames(a, b, 20); dead += !limited(0, &x, &y) || !limited(1, &x, &y);
  }
  printf("  %d rounds: threads still limited after %d, a session without effect after %d; both took %.1f ms at most\n", rounds, stuck, dead, worst); say("at the end");
  end(a); end(b); usleep(20000); say("closed");
}
