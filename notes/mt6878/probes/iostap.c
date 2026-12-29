// SPDX-License-Identifier: GPL-3.0-or-later
// iostap PANEL_SOCKET: touches for iOS alone, through ikernel's panel link (kernel/hostlink.h). Commands on stdin, one
// a line, 0..1 across iOS's screen: "tap X Y", "swipe X1 Y1 X2 Y2 SECONDS" and "light X Y Z SECONDS"; each is answered with the
// CLOCK_MONOTONIC ms of its first touch. Android's `input` touches whatever is on top: a notification's banner,
// another app. Run it with run-as: the socket takes the app's user only. It stays connected as the app does: a touch
// sent right after connecting can reach iOS all at once, its down and its up together.
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
static int fd;
static uint64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000ull + t.tv_nsec; }
static void put(const void *p, size_t n) { if (send(fd, p, n, MSG_NOSIGNAL) != (ssize_t)n) { perror("iostap: send"); exit(1); } }
static uint64_t touch(uint32_t phase, float x, float y) {  // 0 down, 1 move, 2 up
  const uint64_t t = now();
  struct { uint32_t magic, at[2], zero[2]; } when = {0x4D544449, {(uint32_t)t, (uint32_t)(t >> 32)}, {0, 0}};  // 'IDTM'
  struct { uint32_t magic, finger, phase; float x, y; } r = {0x43544449, 0, phase, x, y};  // 'IDTC'
  put(&when, sizeof when); put(&r, sizeof r);
  return t;
}
static void *drain(void *unused) { static char b[1 << 16]; (void)unused; while (recv(fd, b, sizeof b, 0) > 0) {} fprintf(stderr, "iostap: the link closed\n"); exit(1); }
int main(int c, char **v) {
  struct sockaddr_un at = {.sun_family = AF_UNIX};
  if (c != 2 || strlen(v[1]) >= sizeof at.sun_path) return fprintf(stderr, "usage: iostap PANEL_SOCKET < commands\n"), 2;
  strcpy(at.sun_path, v[1]);
  fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
  if (fd < 0 || connect(fd, (struct sockaddr *)&at, sizeof at)) return perror("iostap: connect"), 1;
  const uint32_t no_pictures[5] = {0x504E4449, 1, 0, 0, 0};  // 'IDNP'
  put(no_pictures, sizeof no_pictures);
  pthread_t t;
  if (pthread_create(&t, 0, drain, 0)) return 1;
  usleep(500000);
  char line[128]; float a, b, x, y, s;
  while (fgets(line, sizeof line, stdin)) {
    uint64_t first;
    if (sscanf(line, "tap %f %f", &a, &b) == 2) {
      first = touch(0, a, b); usleep(80000); touch(2, a, b);
    } else if (sscanf(line, "swipe %f %f %f %f %f", &a, &b, &x, &y, &s) == 5) {
      const int n = s / 0.008f > 2 ? (int)(s / 0.008f) : 2;
      first = touch(0, a, b);
      for (int k = 1; k <= n; k++) { usleep((useconds_t)(s * 1e6f / n)); touch(1, a + (x - a) * k / n, b + (y - b) * k / n); }
      touch(2, x, y);
    } else if (sscanf(line, "light %f %f %f %f", &a, &b, &x, &s) == 4) {  // CIE X Y Z, Y in lux, fifty times a second
      first = now();
      for (int k = 0; k < (int)(s * 50); k++) {
        const uint64_t at = now();
        struct { uint32_t magic, at[2], zero[2]; } when = {0x4D544449, {(uint32_t)at, (uint32_t)(at >> 32)}, {0, 0}};
        struct { uint32_t magic, sensor; float x, y, z; } r = {0x4E534449, 6, a, b, x};  // 'IDSN', the ambient light
        put(&when, sizeof when); put(&r, sizeof r); usleep(20000);
      }
    } else { fprintf(stderr, "iostap: what is %s", line); return 2; }
    printf("%.3f\n", first / 1e6); fflush(stdout);
  }
  usleep(100000);
  _exit(0);
}
