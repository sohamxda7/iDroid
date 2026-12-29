// SPDX-License-Identifier: GPL-3.0-or-later
// Cost of renewing a hint session, whether sched_getattr shows the limit, and whether a new session made
// BEFORE the old one is closed ends without a limit.
#include <dlfcn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
struct attr { uint32_t size, policy; uint64_t flags; int32_t nice; uint32_t prio; uint64_t rt, dl, per; uint32_t umin, umax; };
static int64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000LL + t.tv_nsec; }
static int umax(int tid) { struct attr a = {0}; if (syscall(SYS_sched_getattr, tid, &a, sizeof a, 0)) return -1; return a.size >= 56 ? (int)a.umax : -2; }
int main(void) {
  void* l = dlopen("libandroid.so", RTLD_NOW);
  void* (*get)(void) = dlsym(l, "APerformanceHint_getManager");
  void* (*create)(void*, const int32_t*, size_t, int64_t) = dlsym(l, "APerformanceHint_createSession");
  int (*report)(void*, int64_t) = dlsym(l, "APerformanceHint_reportActualWorkDuration");
  void (*end)(void*) = dlsym(l, "APerformanceHint_closeSession");
  void* m = get(); int32_t tid = syscall(SYS_gettid); void* s = create(m, &tid, 1, 6250000);
  for (int r = 0; r < 8; r++) {
    for (int i = 0; i < 60; i++) { int64_t f = now(); while (now() - f < 2000000) {} report(s, 2000000); usleep(6000); }
    int a = umax(tid); usleep(250000); int b = umax(tid); int64_t t0 = now(); int u = umax(tid); int64_t t1 = now();
    void* n = create(m, &tid, 1, 6250000); int64_t t2 = now(); end(s); int64_t t3 = now(); s = n;
    usleep(20000); int c = umax(tid); usleep(500000);
    printf("limit after frames %d, 250 ms later %d (%d), after renewal %d, 0.5 s on %d | getattr %lld us, create %lld us, close %lld us\n", a, b, u, c, umax(tid), (long long)(t1-t0)/1000, (long long)(t2-t1)/1000, (long long)(t3-t2)/1000);
  }
  return 0;
}
