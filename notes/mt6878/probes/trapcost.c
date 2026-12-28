// SPDX-License-Identifier: GPL-3.0-or-later
// What one undefined instruction costs when a SIGILL handler steps over it, on each kind of core:
// the floor under ikernel's emulation of an instruction the CPU lacks (its handler does more).
#define _GNU_SOURCE
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <ucontext.h>

static void on_ill(int sig, siginfo_t* si, void* uc) {
  (void)sig, (void)si;
  ((ucontext_t*)uc)->uc_mcontext.pc += 4;
}
static int64_t now(clockid_t c) {
  struct timespec t;
  clock_gettime(c, &t);
  return t.tv_sec * 1000000000ll + t.tv_nsec;
}
static int cmp(const void* a, const void* b) {
  const double x = *(const double*)a, y = *(const double*)b;
  return (x > y) - (x < y);
}
int main(void) {
  struct sigaction sa = {.sa_sigaction = on_ill, .sa_flags = SA_SIGINFO};
  sigaction(SIGILL, &sa, NULL);
  for (int cpu = 0; cpu < 8; ++cpu) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(cpu, &set);
    if (sched_setaffinity(0, sizeof set, &set)) {
      printf("cpu%d not allowed\n", cpu);
      continue;
    }
    double batch[60];
    for (int b = 0; b < 60; ++b) {
      const int64_t t = now(CLOCK_THREAD_CPUTIME_ID);
      for (int i = 0; i < 2000; ++i) __asm__ volatile(".inst 0xdac10020" ::: "x0", "memory");  // pacia x0, x1
      batch[b] = (now(CLOCK_THREAD_CPUTIME_ID) - t) / 2000.0;
    }
    qsort(batch, 60, sizeof *batch, cmp);
    printf("cpu%d: least %.0f ns, median %.0f ns a trap (cpu time)\n", cpu, batch[0], batch[30]);
  }
  return 0;
}
