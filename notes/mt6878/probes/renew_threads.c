// SPDX-License-Identifier: GPL-3.0-or-later
// renew_threads: whether a session still acts on its threads after it was made anew, and after its thread list changed (setThreads), in every
// order that matters. Run as an app that is in front (run-as PACKAGE ./renew_threads). After each step: 0.7 s of 60 Hz frames far inside
// the target, then the threads' own scheduler limits (uclamp.max): a working session on MediaTek's service leaves them low, 1024 is none.
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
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
static int32_t t[4];
static const int64_t kTarget = 12500000;
static void* idle(void* p) { *(int32_t*)p = syscall(SYS_gettid); for (;;) { int64_t f = now(); while (now() - f < 200000) {} usleep(16000); } return 0; }
static void frames(const char* what, void* s) {
  int rc = 0;
  for (int i = 0; i < 42; i++) { int64_t f = now(); while (now() - f < 4000000) {} rc |= report(s, now() - f); usleep(12000); }
  printf("  %-44s limits %4d %4d %4d %4d%s\n", what, umax(t[0]), umax(t[1]), umax(t[2]), umax(t[3]), rc ? "  (a report failed)" : ""); fflush(stdout);
}
int main(void) {
  void* l = dlopen("libandroid.so", RTLD_NOW);
  void* (*get)(void) = dlsym(l, "APerformanceHint_getManager");
  create = dlsym(l, "APerformanceHint_createSession"); report = dlsym(l, "APerformanceHint_reportActualWorkDuration");
  end = dlsym(l, "APerformanceHint_closeSession"); set = dlsym(l, "APerformanceHint_setThreads"); mgr = get();
  t[0] = syscall(SYS_gettid); pthread_t p; for (int i = 1; i < 4; i++) pthread_create(&p, 0, idle, &t[i]); usleep(50000);
  void *s, *n;
  puts("thread list changed, never made anew"); s = create(mgr, t, 2, kTarget); frames("two threads", s);
  printf("  setThreads %d\n", set(s, t, 3)); frames("three threads", s); printf("  setThreads %d\n", set(s, t, 4)); frames("four threads", s); end(s); usleep(300000);
  puts("made anew: the new one first, then the old one closed"); s = create(mgr, t, 2, kTarget); frames("two threads", s);
  n = create(mgr, t, 2, kTarget); end(s); s = n; frames("made anew", s); printf("  setThreads %d\n", set(s, t, 3)); frames("three threads", s);
  printf("  setThreads %d\n", set(s, t, 4)); frames("four threads", s); end(s); usleep(300000);
  puts("made anew: the old one closed first"); s = create(mgr, t, 2, kTarget); frames("two threads", s);
  end(s); s = create(mgr, t, 2, kTarget); frames("made anew", s); printf("  setThreads %d\n", set(s, t, 3)); frames("three threads", s);
  printf("  setThreads %d\n", set(s, t, 4)); frames("four threads", s); end(s);
}
