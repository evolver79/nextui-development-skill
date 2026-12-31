#include "png.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static void be32(unsigned char *p, unsigned long v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void chunk(FILE *f, const char *kind, const unsigned char *data, unsigned long n) {
  unsigned char b[4]; unsigned long c = crc32(0, (const unsigned char *)kind, 4); if (n) c = crc32(c, data, n);
  be32(b, n); fwrite(b, 1, 4, f); fwrite(kind, 1, 4, f); if (n) fwrite(data, 1, n, f);
  be32(b, c); fwrite(b, 1, 4, f);
}
int png_write(const char *path, const unsigned char *rgb, int w, int h) {
  unsigned long raw = (unsigned long)(w * 3 + 1) * h, n = compressBound(raw); unsigned char head[13] = {0};
  unsigned char *in = malloc(raw), *out = malloc(n); FILE *f = in && out ? fopen(path, "wb") : NULL;
  if (!f) { free(in); free(out); return 1; }
  for (int y = 0; y < h; y++) { in[(w * 3 + 1) * y] = 0; memcpy(in + (w * 3 + 1) * y + 1, rgb + w * 3 * y, w * 3); }
  compress(out, &n, in, raw); be32(head, w); be32(head + 4, h); head[8] = 8; head[9] = 2;
  fwrite("\x89PNG\r\n\x1a\n", 1, 8, f); chunk(f, "IHDR", head, 13); chunk(f, "IDAT", out, n); chunk(f, "IEND", NULL, 0);
  free(in); free(out); return fclose(f);
}
