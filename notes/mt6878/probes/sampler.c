// SPDX-License-Identifier: GPL-3.0-or-later
// sampler: with no argument, print CLOCK_MONOTONIC in ms. With a file name, sample every 50 ms until that
// file exists: time, three CPU clocks, free memory, swap and fault counters, memory pressure.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static double mono(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static size_t slurp(const char *p, char *b, size_t n) {
  FILE *f = fopen(p, "re"); if (!f) { b[0] = 0; return 0; }
  size_t r = fread(b, 1, n - 1, f); b[r] = 0; fclose(f); return r;
}
static long field(const char *b, const char *k) { const char *p = strstr(b, k); return p ? atol(p + strlen(k)) : -1; }
int main(int c, char **v) {
  if (c < 2) { printf("%.3f\n", mono()); return 0; }
  static char vm[32768], mi[8192], b[256], pr[512];
  while (access(v[1], F_OK)) {
    printf("%.1f", mono());
    const int cpus[] = {0, 4, 7};
    for (int i = 0; i < 3; i++) { char p[96]; snprintf(p, sizeof p, "/sys/devices/system/cpu/cpu%d/cpufreq/scaling_cur_freq", cpus[i]); slurp(p, b, sizeof b); printf(" %ld", atol(b) / 1000); }
    slurp("/proc/meminfo", mi, sizeof mi); slurp("/proc/vmstat", vm, sizeof vm);
    printf(" %ld %ld %ld %ld %ld", field(mi, "MemAvailable:") / 1024, field(vm, "\npswpin "), field(vm, "\npswpout "), field(vm, "\npgmajfault "), field(vm, "\npgsteal_direct "));
    slurp("/proc/pressure/memory", pr, sizeof pr); const char *f = strstr(pr, "full"), *t = f ? strstr(f, "total=") : 0, *s = strstr(pr, "total=");
    printf(" %lld %lld\n", s ? atoll(s + 6) : -1, t ? atoll(t + 6) : -1);
    usleep(50000);
  }
}
