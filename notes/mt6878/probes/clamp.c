// SPDX-License-Identifier: GPL-3.0-or-later
// clamp SECONDS PID:TID...: every 10 ms, the big and little clocks and each thread's scheduler clamps and load.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static double mono(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static size_t slurp(const char *p, char *b, size_t n) { FILE *f = fopen(p, "re"); if (!f) { b[0] = 0; return 0; } size_t r = fread(b, 1, n - 1, f); b[r] = 0; fclose(f); return r; }
static long field(const char *b, const char *k) { const char *p = strstr(b, k); if (!p) return -1; p = strchr(p, ':'); return p ? atol(p + 1) : -1; }
int main(int c, char **v) {
  static char s[16384]; char b[64], p[128]; double end = mono() + atof(v[1]) * 1000;
  while (mono() < end) {
    printf("%.1f", mono());
    slurp("/sys/devices/system/cpu/cpu4/cpufreq/scaling_cur_freq", b, sizeof b); printf(" %ld", atol(b) / 1000);
    slurp("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", b, sizeof b); printf(" %ld", atol(b) / 1000);
    for (int i = 2; i < c; i++) {
      int pid = atoi(v[i]), tid = atoi(strchr(v[i], ':') + 1);
      snprintf(p, sizeof p, "/proc/%d/task/%d/sched", pid, tid); slurp(p, s, sizeof s);
      printf(" | %ld %ld %ld %ld %ld", field(s, "se.avg.util_avg"), field(s, "\nuclamp.min"), field(s, "\nuclamp.max"), field(s, "effective uclamp.min"), field(s, "effective uclamp.max"));
    }
    printf("\n"); usleep(10000);
  }
}
