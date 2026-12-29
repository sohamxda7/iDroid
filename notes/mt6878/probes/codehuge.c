// SPDX-License-Identifier: GPL-3.0-or-later
// codehuge CPU: whether an app may have 2 MB pages of code from a memfd (MADV_COLLAPSE, Linux 6.1), mapped private and
// executable as ikernel maps its copies of the shared cache, and what a jump to another page costs with and without.
#define _GNU_SOURCE
#include <errno.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#define H (2ul << 20)
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e9 + t.tv_nsec; }
static long pmd(void *at) {
  FILE *f = fopen("/proc/self/smaps", "r"); char l[512]; unsigned long a, b; int in = 0; long kb = -1;
  while (fgets(l, sizeof l, f)) {
    if (sscanf(l, "%lx-%lx ", &a, &b) == 2 && strchr(l, '-') < l + 20) in = (uintptr_t)at >= a && (uintptr_t)at < b;
    if (in && sscanf(l, "ShmemPmdMapped: %ld", &kb) == 1) break;
  }
  fclose(f); return kb;
}
int main(int c, char **v) {
  cpu_set_t s; CPU_ZERO(&s); CPU_SET(c > 1 ? atoi(v[1]) : 7, &s); sched_setaffinity(0, sizeof s, &s);
  const size_t blocks = 12, len = blocks * H;
  int fd = syscall(SYS_memfd_create, "codehuge", 1);
  if (fd < 0 || ftruncate(fd, len)) return perror("memfd"), 1;
  char *res = mmap(0, len + H, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  char *at = (char *)(((uintptr_t)res + H - 1) & ~(H - 1));
  uint32_t *w = mmap(0, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  if (w == MAP_FAILED) return perror("map"), 1;
  for (int n = 256; n <= 4096; n *= 2) {
    // a ring of n direct branches, each to another page and another line of it, in a random order; x0 counts laps
    static uint32_t p[6144], o[6144]; srand(1);
    for (int i = 0; i < 6144; i++) p[i] = i;
    for (int i = 6143; i > 0; i--) { int j = rand() % (i + 1); uint32_t t = p[i]; p[i] = p[j]; p[j] = t; }
    for (int i = 0; i < n; i++) o[i] = p[i] * 1024 + 16 * (rand() % 60);
    for (int i = 0; i < n; i++) {
      uint32_t *q = w + o[i]; int32_t d = (int32_t)(o[(i + 1) % n]) - (int32_t)o[i];
      if (i < n - 1) q[0] = 0x14000000u | (d & 0x3FFFFFF);
      else { q[0] = 0xF1000400u; q[1] = 0x54000040u; q[2] = 0x14000000u | ((d - 2) & 0x3FFFFFF); q[3] = 0xD65F03C0u; }  // subs x0,x0,#1; b.eq +2; b first; ret
    }
    double r[2]; long k[2] = {0, 0}; int err = 0;
    for (int huge = 0; huge < 2; huge++) {
      char *x = mmap(at, len, PROT_READ | PROT_EXEC, MAP_PRIVATE | MAP_FIXED, fd, 0);
      if (x == MAP_FAILED) return perror("map code"), 1;
      if (huge && madvise(x, len, 25 /* MADV_COLLAPSE */)) err = errno;
      __builtin___clear_cache(x, x + len);
      void (*f)(long) = (void (*)(long))(x + 4ul * o[0]);
      f(200); double best = 1e30;
      for (int t = 0; t < 7; t++) { double a = now(); f(2000000 / n); a = now() - a; if (a < best) best = a; }
      r[huge] = best / (2000000 / n) / n; k[huge] = pmd(x + 4ul * o[0]);
    }
    printf("%5d pages: %5.2f ns a jump with 4 KB pages (%ld KB huge), %5.2f ns with 2 MB (%ld KB huge)%s%s\n", n, r[0], k[0], r[1], k[1], err ? ", collapse: " : "", err ? strerror(err) : "");
    // small pages again for the next size
    munmap(w, len); close(fd); fd = syscall(SYS_memfd_create, "codehuge", 1); if (ftruncate(fd, len)) return 1;
    w = mmap(0, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  }
  return 0;
}
