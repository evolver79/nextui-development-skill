// Presses a button on a NextUI handheld, by the name printed on it, for tests over SSH.
//   press list                         the input devices, and which of them is the gamepad
//   press [-n] [-t MS] BUTTON...       up down left right a b x y l1 r1 l2 r2 l3 r3 select start menu, one after another
//                                      -n: say what would be sent and send nothing. -t: how long each is held (80 ms)
//   a number between buttons waits that many ms:  press down 300 a
// Build:  aarch64-linux-gnu-gcc -O2 -static -o press press.c
//         without that compiler, in a pak's folder made with new_pak.sh, after ./package.sh, with press.c copied there:
//         docker run --rm -v "$PWD:/w" -w /w NAME-build aarch64-linux-gnu-gcc -O2 -static -o press press.c   (NAME-build: see package.sh)
// On screen it can't be told from a real press: look at the screen before and after (fbgrab.sh).
#include <ctype.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

typedef struct { const char *name; int type, code, value; } Button;
// The codes are what each driver sends; their names in linux/input.h (BTN_A...) don't match what's printed on the buttons
static const Button trimui[] = {   // "TRIMUI Player1": tg5040
  {"b", EV_KEY, 304, 1}, {"a", EV_KEY, 305, 1}, {"y", EV_KEY, 307, 1}, {"x", EV_KEY, 308, 1}, {"l1", EV_KEY, 310, 1}, {"r1", EV_KEY, 311, 1},
  {"select", EV_KEY, 314, 1}, {"start", EV_KEY, 315, 1}, {"menu", EV_KEY, 316, 1}, {"l3", EV_KEY, 317, 1}, {"r3", EV_KEY, 318, 1},
  {"l2", EV_ABS, ABS_Z, 255}, {"r2", EV_ABS, ABS_RZ, 255}, {0} };
static const Button anbernic[] = {   // "ANBERNIC-keys": h700
  {"a", EV_KEY, 304, 1}, {"b", EV_KEY, 305, 1}, {"y", EV_KEY, 306, 1}, {"x", EV_KEY, 307, 1}, {"l1", EV_KEY, 308, 1}, {"r1", EV_KEY, 309, 1},
  {"select", EV_KEY, 310, 1}, {"start", EV_KEY, 311, 1}, {"menu", EV_KEY, 312, 1}, {"l3", EV_KEY, 313, 1}, {"l2", EV_KEY, 314, 1},
  {"r2", EV_KEY, 315, 1}, {"r3", EV_KEY, 316, 1}, {0} };
static const Button dpad[] = {
  {"up", EV_ABS, ABS_HAT0Y, -1}, {"down", EV_ABS, ABS_HAT0Y, 1}, {"left", EV_ABS, ABS_HAT0X, -1}, {"right", EV_ABS, ABS_HAT0X, 1}, {0} };

static const Button *find(const Button *b, const char *name) {
  for (; b->name; b++) if (!strcmp(b->name, name)) return b;
  return 0;
}
static int has(int fd, int type, int code) {   // whether the device can send this code at all
  unsigned long bits[KEY_MAX / (8 * sizeof(long)) + 1] = {0};
  if (ioctl(fd, EVIOCGBIT(type, sizeof bits), bits) < 0) return 0;
  return bits[code / (8 * sizeof(long))] >> (code % (8 * sizeof(long))) & 1;
}
static int put(int fd, int type, int code, int value) {
  struct input_event e[2]; memset(e, 0, sizeof e);
  e[0].type = type; e[0].code = code; e[0].value = value; e[1].type = EV_SYN; e[1].code = SYN_REPORT;
  if (write(fd, e, sizeof e) == (ssize_t)sizeof e) return 0;
  perror("press: write"); return 1;
}

int main(int argc, char **argv) {
  int dry = 0, hold = 80, i = 1, pad = -1; const Button *map = 0;
  for (; i < argc && argv[i][0] == '-'; i++) {
    if (!strcmp(argv[i], "-n")) dry = 1;
    else if (!strcmp(argv[i], "-t") && i + 1 < argc) hold = atoi(argv[++i]);
    else { fprintf(stderr, "press: unknown option %s\n", argv[i]); return 2; }
  }
  if (i >= argc || hold < 1 || hold > 10000) { fprintf(stderr, "usage: press list | press [-n] [-t MS] BUTTON|MS...\n"); return 2; }
  int list = !strcmp(argv[i], "list");
  for (int n = 0; n < 32; n++) {   // by name: the numbers differ between devices and firmware
    char path[32], name[128] = ""; snprintf(path, sizeof path, "/dev/input/event%d", n);
    int fd = open(path, list || dry ? O_RDONLY : O_RDWR); if (fd < 0) continue;
    ioctl(fd, EVIOCGNAME(sizeof name - 1), name);
    const Button *m = strstr(name, "TRIMUI Player") ? trimui : strstr(name, "ANBERNIC-keys") ? anbernic : 0;
    if (list) {
      printf("%s  %s%s\n", path, name, m ? "  <- gamepad" : "");
      if (m) for (int k = 0; k < 2; k++) for (const Button *b = k ? dpad : m; b->name; b++)
        printf("  %-6s type %d code %d%s\n", b->name, b->type, b->code, has(fd, b->type, b->code) ? "" : "  NOT on this device");
    }
    if (m && pad < 0) { pad = fd; map = m; } else close(fd);
  }
  if (pad < 0) { fprintf(stderr, "press: no gamepad known to this program (run: press list)\n"); return 1; }
  if (list) return 0;
  for (int k = i; k < argc; k++) {   // all checked before the first is pressed
    const Button *b = find(map, argv[k]); if (!b) b = find(dpad, argv[k]);
    if (!b && !isdigit((unsigned char)argv[k][0])) { fprintf(stderr, "press: no button %s\n", argv[k]); return 2; }
    if (b && !has(pad, b->type, b->code)) { fprintf(stderr, "press: this device has no %s\n", argv[k]); return 1; }
  }
  for (; i < argc; i++) {
    const Button *b = find(map, argv[i]); if (!b) b = find(dpad, argv[i]);
    if (!b) { int ms = atoi(argv[i]); if (dry) printf("wait %d ms\n", ms); else usleep(ms * 1000); continue; }
    if (dry) { printf("%s: type %d code %d value %d, then 0\n", b->name, b->type, b->code, b->value); continue; }
    int bad = put(pad, b->type, b->code, b->value); usleep(hold * 1000);
    bad |= put(pad, b->type, b->code, 0); usleep(60000);   // let go even if the press failed
    if (bad) return 1;
  }
  return 0;
}
