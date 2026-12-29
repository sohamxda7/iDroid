// SPDX-License-Identifier: GPL-3.0-or-later
// linkwatch PANEL_SOCKET SECONDS: what iOS tells its panel (kernel/hostlink.h), with CLOCK_MONOTONIC ms: the display's
// colour matrix ('IDCX'), its brightness and power ('IDPW') and the rate it wants of each sensor ('IDSR'). Sends no input.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static int fd; static double end;
static void get(void *p, size_t n) {
  for (char *c = p; n;) {
    struct pollfd f = {fd, POLLIN, 0}; double left = end - now();
    if (left <= 0 || poll(&f, 1, (int)left + 1) == 0) { fflush(stdout); exit(0); }
    ssize_t r = read(fd, c, n); if (r <= 0) { fflush(stdout); fprintf(stderr, "the link closed\n"); exit(1); }
    c += r; n -= (size_t)r;
  }
}
int main(int c, char **v) {
  struct sockaddr_un at = {.sun_family = AF_UNIX};
  if (c != 3 || strlen(v[1]) >= sizeof at.sun_path) return 2;
  strcpy(at.sun_path, v[1]); end = now() + atof(v[2]) * 1e3;
  fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
  if (fd < 0 || connect(fd, (struct sockaddr *)&at, sizeof at)) return perror("linkwatch: connect"), 1;
  const uint32_t ask[2][5] = {{0x504E4449, 1}, {0x4F434449, 1}};  // 'IDNP': no pictures; 'IDCO': the colour matrix
  if (write(fd, ask, sizeof ask) != sizeof ask) return 1;
  for (;;) {
    uint32_t h[4]; get(h, sizeof h); double t = now();
    if (h[0] == 0x58434449) { float m[9]; get(m, sizeof m); printf("%.1f matrix", t); for (int i = 0; i < 9; i++) printf(" %.5f", m[i]); puts(""); }
    else if (h[0] == 0x57504449) printf("%.1f power %u rate %u slider %d\n", t, h[1], h[2], (int)h[3] - 1);
    else if (h[0] == 0x52534449) printf("%.1f sensor %u every %u us\n", t, h[1], h[2]);
    else if (h[0] == 0x42464449 || h[0] == 0x42434449) { static char b[1 << 16]; size_t n = (size_t)h[1] * h[2] * 4; while (n) { size_t k = n < sizeof b ? n : sizeof b; get(b, k); n -= k; } }
    else printf("%.1f record %.4s\n", t, (char *)h);
  }
}
